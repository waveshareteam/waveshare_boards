import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch


import board_pack as bp


class BoardPackTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.add_board('alpha')
        self.add_board('display/beta')
        self.write('ci/versions.json', (bp.ROOT / 'ci/versions.json').read_text())
        self.write('idf_component.yml', 'dependencies:\n  espressif/esp_board_manager:\n    version: ">=0.7.5"\n')
        self.boards = bp.discover(self.root)

    def write(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding='utf-8')

    def add_board(self, directory, name=None):
        self.write(f'{directory}/board_info.yaml', f'board: {name or Path(directory).name}\nchip: esp32s3\n')
        self.write(f'{directory}/board_devices.yaml', 'devices: []\n')
        self.write(f'{directory}/board_peripherals.yaml', 'peripherals: []\n')

    def git(self, *args):
        return subprocess.check_output(['git', *args], cwd=self.root, stderr=subprocess.DEVNULL).decode().strip()

    def initialize_git(self):
        self.git('init', '-q')
        self.git('config', 'user.name', 'Test')
        self.git('config', 'user.email', 'test@example.invalid')
        self.git('add', '.')
        self.git('commit', '-qm', 'Initial fixture')
        return self.git('rev-parse', 'HEAD')

    def cli(self, *args):
        # Copy the real CLI into a fixture repository to exercise its default ROOT.
        self.write('ci/scripts/board_pack.py', (bp.ROOT / 'ci/scripts/board_pack.py').read_text())
        shutil.copy(bp.ROOT / 'ci/scripts/idf_release.py', self.root / 'ci/scripts')
        output = self.root / 'outputs.txt'
        result = subprocess.run([sys.executable, 'ci/scripts/board_pack.py', *args],
                                cwd=self.root, env={**os.environ, 'GITHUB_OUTPUT': str(output)},
                                capture_output=True, text=True)
        values = dict(line.split('=', 1) for line in output.read_text().splitlines()) if output.exists() else {}
        return result, values

    def matrix_boards(self, base):
        result, values = self.cli('matrix', '--base', base, '--bmgr', '0.7.5')
        self.assertEqual(0, result.returncode, result.stderr)
        return {cell['board'] for cell in json.loads(values['matrix'])['include']}

    def test_discovery_excludes_generated_and_upstream(self):
        for root in ('ci', 'managed_components', 'components', 'firmware', 'libraries', '.hidden'):
            self.add_board(f'{root}/ignored')
        self.assertEqual(['alpha', 'beta'], [b['board'] for b in bp.discover(self.root)])

    def test_invalid_or_duplicate_board_fails(self):
        self.add_board('other/alpha')
        with self.assertRaises(ValueError):
            bp.discover(self.root)
        shutil.rmtree(self.root / 'other')
        self.add_board('wrong', name='different')
        with self.assertRaises(ValueError):
            bp.discover(self.root)

    def test_missing_or_malformed_yaml_fails(self):
        self.write('alpha/board_info.yaml', '[]')
        with self.assertRaises(ValueError):
            bp.discover(self.root)
        self.add_board('alpha')
        (self.root / 'alpha/board_devices.yaml').unlink()
        with self.assertRaises(FileNotFoundError):
            bp.discover(self.root)

    def test_depth_is_checked(self):
        self.add_board('boards/esp32s3/deep')
        with self.assertRaises(ValueError):
            bp.discover(self.root)

    def test_grouped_board_component_routes_through_workflow_cli(self):
        self.add_board('boards/gamma')
        base = self.initialize_git()
        self.write('boards/gamma/components/custom/source.c', 'int value;\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Board component fixture')
        result, values = self.cli('matrix', '--base', base, '--bmgr', '0.7.5')
        self.assertEqual(0, result.returncode, result.stderr)
        cells = json.loads(values['matrix'])['include']
        self.assertEqual(1, len(cells))
        self.assertEqual({'gamma'}, {c['board'] for c in cells})
        routed = bp.route(bp.discover(self.root), ['boards/gamma/components/custom/CHANGELOG.md'])
        self.assertTrue(routed['docs_only'])
        self.assertEqual([], routed['boards'])

    def test_pack_version_change_preserves_board_scope(self):
        manifest = 'version: "0.3.6"\n' + (self.root / 'idf_component.yml').read_text()
        self.write('idf_component.yml', manifest)
        base = self.initialize_git()
        self.write('idf_component.yml', manifest.replace('0.3.6', '0.3.7'))
        self.git('commit', '-qam', 'Bump pack version')
        self.assertEqual(set(), self.matrix_boards(base))

        self.write('alpha/board_devices.yaml', 'devices: []  # board revision\n')
        self.git('commit', '-qam', 'Change alpha')
        self.assertEqual({'alpha'}, self.matrix_boards(base))

        self.write('idf_component.yml', manifest.replace('>=0.7.5', '>=0.7.6'))
        self.git('commit', '-qam', 'Change dependency')
        self.assertEqual({'alpha', 'beta'}, self.matrix_boards(base))

    def test_shared_header_selects_direct_and_transitive_consumers(self):
        self.add_board('boards/gamma')
        self.write('alpha/setup_device.c', '#include "../include/panel.h"\n')
        self.write('display/beta/setup_device.c', '#include "../../include/wrapper.h"\n')
        self.write('include/wrapper.h', '#include "panel.h"\n')
        self.write('include/panel.h', '#define HEIGHT 480\n')
        base = self.initialize_git()
        self.write('include/panel.h', '#define HEIGHT 502\n')
        self.git('commit', '-qam', 'Change shared panel')
        self.assertEqual({'alpha', 'beta'}, self.matrix_boards(base))

    def test_removed_and_renamed_headers_route_old_and_new_consumers(self):
        self.add_board('boards/gamma')
        for directory, path in [('alpha', '../include/old.h'), ('display/beta', '../../include/new.h')]:
            self.write(f'{directory}/setup_device.c',
                       f'#if __has_include("{path}")\n#include "{path}"\n#endif\n')
        self.write('include/old.h', '#define PRESENT 1\n')
        base = self.initialize_git()
        self.git('rm', 'include/old.h')
        self.git('commit', '-qm', 'Remove optional header')
        self.assertEqual({'alpha'}, self.matrix_boards(base))

        self.write('include/new.h', '#define PRESENT 1\n')
        self.git('add', 'include/new.h')
        self.git('commit', '-qm', 'Provide header at the new path')
        self.assertEqual({'alpha', 'beta'}, self.matrix_boards(base))

    def test_docs_beside_source_select_zero(self):
        for path in ('README.md', 'alpha/README.md', 'ci/test_app/README.md',
                     'examples/esp-idf/app/README.md', 'examples/arduino/sketch/README.md',
                     'libraries/lib/README.md', 'docs/catalog.svg'):
            with self.subTest(path=path):
                result = bp.route(self.boards, [path])
                self.assertEqual([], result['boards'])
                self.assertTrue(result['docs_only'])

    def test_direct_shared_global_and_governance(self):
        selected = bp.route(self.boards, ['alpha/setup_device.c'])
        self.assertEqual(['alpha'], [b['board'] for b in selected['boards']])
        for path in ('ci/test_app/main/main.c', 'include/waveshare_amoled.h', 'idf_component.yml', 'ci/versions.json',
                     '.github/workflows/ci.yml', 'ci/scripts/test_board_pack.py'):
            self.assertEqual(self.boards, bp.route(self.boards, [path])['boards'])
        for path in ('LICENSE', '.gitignore', '.github/ISSUE_TEMPLATE/bug_report.yml'):
            self.assertEqual([], bp.route(self.boards, [path])['boards'])
        self.assertEqual(['unclassified.c'], bp.route(self.boards, ['unclassified.c'])['unknown'])

    def test_mixed_firmware_scope(self):
        paths = ['firmware/README.md', 'firmware/app/main.c', 'firmware/app/sdkconfig.defaults',
                 'firmware/factory.bin', 'firmware/resources.zip']
        result = bp.route(self.boards, paths)
        self.assertEqual([], result['boards'])
        self.assertFalse(result['docs_only'])
        self.assertEqual(['documentation', 'source_or_config', 'source_or_config', 'binary', 'archive'],
                         [p['kind'] for p in result['firmware']])

    def test_workflow_docs_command_and_output(self):
        base = self.initialize_git()
        self.write('alpha/README.md', '# Documentation\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'Documentation fixture')
        result, values = self.cli('matrix', '--base', base)
        self.assertEqual(0, result.returncode, result.stderr)
        self.assertEqual('false', values['has_builds'])
        self.assertEqual('true', values['docs_only'])
        self.assertEqual({'include': []}, json.loads(values['matrix']))

    def test_empty_and_missing_diff_fail_cli(self):
        base = self.initialize_git()
        for ref in (base, 'missing-ref'):
            result, values = self.cli('matrix', '--base', ref)
            self.assertEqual(2, result.returncode)
            self.assertEqual({}, values)
        with self.assertRaises(ValueError):
            bp.route(self.boards, [])

    def test_real_rename_and_deletion_include_old_path(self):
        self.write('alpha/source.c', 'int value;\n')
        base = self.initialize_git()
        self.git('mv', 'alpha/source.c', 'display/beta/source.c')
        self.git('commit', '-qm', 'Move fixture')
        paths = bp.changed_paths(self.root, base)
        self.assertEqual({'alpha/source.c', 'display/beta/source.c'}, set(paths))
        self.assertEqual(self.boards, bp.route(self.boards, paths)['boards'])
        old = self.git('rev-parse', 'HEAD')
        self.git('rm', '-r', 'alpha')
        self.git('commit', '-qm', 'Remove fixture')
        remaining = bp.discover(self.root)
        self.assertEqual(remaining, bp.route(remaining, bp.changed_paths(self.root, old))['boards'])

    def test_renamed_board_and_former_consumer_are_selected(self):
        self.add_board('boards/gamma')
        self.write('alpha/pin.h', '#define PIN 9\n')
        self.write('display/beta/setup_device.c',
                   '#if __has_include("../../alpha/pin.h")\nint pin_available = 1;\n#endif\n')
        base = self.initialize_git()
        self.git('mv', 'alpha', 'boards/delta')
        self.add_board('boards/delta')
        self.git('commit', '-qam', 'Rename alpha to delta')
        self.assertEqual({'beta', 'delta'}, self.matrix_boards(base))

        renamed = self.git('rev-parse', 'HEAD')
        self.git('rm', '-r', 'boards/delta')
        self.git('commit', '-qm', 'Remove unused board')
        self.assertEqual(set(), self.matrix_boards(renamed))

    def test_registry_exact_stable_endpoints(self):
        from idf_component_tools.utils import ComponentVersion
        releases = [SimpleNamespace(version=ComponentVersion(v)) for v in
                    ('0.7.5', '0.9.0', '0.10.0', '1.0.0-rc1')]
        with patch('idf_component_tools.registry.service_details.get_storage_client') as client:
            client.return_value.versions.return_value.versions = releases
            self.assertEqual(['0.7.5', '0.10.0'], bp.registry_versions(self.root))
            client.return_value.versions.return_value.versions = releases[:1]
            self.assertEqual(['0.7.5'], bp.registry_versions(self.root))
            client.return_value.versions.side_effect = RuntimeError('registry unavailable')
            with self.assertRaises(RuntimeError):
                bp.registry_versions(self.root)

    def test_full_matrix_cli_records_exact_tooling(self):
        result, values = self.cli('matrix', '--all', '--bmgr', '0.7.5')
        self.assertEqual(0, result.returncode, result.stderr)
        cells = json.loads(values['matrix'])['include']
        config = json.loads((self.root / 'ci/versions.json').read_text())
        self.assertEqual(2, len(cells))
        self.assertEqual({config['idf']}, {c['idf'] for c in cells})
        self.assertEqual({config['component_manager']}, {c['component_manager'] for c in cells})
        self.assertEqual('true', values['has_builds'])
        for cell in cells:
            self.assertEqual({'board', 'target', 'idf', 'bmgr', 'component_manager', 'bmgr_assist'}, set(cell))

    def test_matrix_covers_every_target_on_one_stable_release(self):
        self.add_board('gamma')
        self.write('gamma/board_info.yaml', 'board: gamma\nchip: esp32s31\n')
        boards = bp.discover(self.root)
        cells = bp.matrix(self.root, boards, ['0.7.5', '0.7.6'])['include']
        self.assertEqual(6, len(cells))
        self.assertEqual(2, sum(c['target'] == 'esp32s31' for c in cells))
        self.assertEqual(1, len({c['idf'] for c in cells}))
        for invalid in (['v6.1.1', 'v6.2'], 'v6.2-rc1', 'latest'):
            self.write('ci/versions.json', json.dumps({'idf': invalid}))
            with self.assertRaises(ValueError):
                bp.matrix(self.root, boards, ['0.7.5'])

    def test_pin_is_exact_and_preserves_pack(self):
        self.write('ci/test_app/main/idf_component.yml',
                   'dependencies:\n  espressif/esp_board_manager:\n    version: "*"\n  waveshare_boards:\n    override_path: ../../../\n')
        result, _ = self.cli('pin', '0.7.5')
        self.assertEqual(0, result.returncode)
        deps = bp.load_yaml(self.root / 'ci/test_app/main/idf_component.yml')['dependencies']
        self.assertEqual('==0.7.5', deps['espressif/esp_board_manager']['version'])
        self.assertEqual('../../../', deps['waveshare_boards']['override_path'])
        for value in ('*', '0.7.5;false', '1.0.0-rc1'):
            with self.assertRaises(ValueError):
                bp.pin(self.root, value)


if __name__ == '__main__':
    unittest.main()

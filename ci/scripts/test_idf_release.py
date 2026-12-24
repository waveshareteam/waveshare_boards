import json
from pathlib import Path
import tempfile
import unittest

import yaml

from idf_release import VERSIONS, candidate, update, version


class IDFReleaseTests(unittest.TestCase):
    def test_highest_stable_numeric_release_wins(self):
        releases = [dict(tag_name=tag, draft=False, prerelease=False)
                    for tag in ('v5.5.7', 'v6.1.9', 'v6.1.10', 'v6.2-beta1', 'v6.2-rc1')]
        releases.extend([dict(tag_name='v7.0', draft=True, prerelease=False),
                         dict(tag_name='v6.2', draft=False, prerelease=True)])
        self.assertEqual('v6.1.10', candidate('v6.1.1', releases))
        self.assertEqual('', candidate('v6.1.10', releases))
        self.assertEqual('', candidate('v6.2', releases))
        self.assertEqual(version('v6.2'), version('v6.2.0'))
        with self.assertRaises(ValueError):
            candidate('v6.1.1', [])

    def test_only_upgrades_the_idf_field(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'versions.json'
            pins = {'idf': 'v6.1.1', 'component_manager': 'example==1.0'}
            path.write_text(json.dumps(pins))
            for tag in ('v5.5.7', 'v6.1.1', 'v6.2-rc1', 'v7.0\nuntrusted', 'latest', 'v06.2'):
                with self.assertRaises(ValueError):
                    update(path, tag)
                self.assertEqual(pins, json.loads(path.read_text()))
            update(path, 'v6.2')
            self.assertEqual(dict(pins, idf='v6.2'), json.loads(path.read_text()))

    def test_write_access_only_after_full_validation(self):
        path = VERSIONS.parents[1] / '.github/workflows/update-idf.yml'
        workflow = yaml.load(path.read_text(), Loader=yaml.BaseLoader)
        jobs = workflow['jobs']
        self.assertEqual('read', workflow['permissions']['contents'])
        self.assertEqual('./.github/workflows/ci.yml', jobs['validate']['uses'])
        self.assertEqual('true', jobs['validate']['with']['full_validation'])
        self.assertIn('needs.detect.outputs.candidate', jobs['validate']['with']['candidate_idf'])
        self.assertEqual(['detect', 'validate'], jobs['propose']['needs'])
        self.assertEqual('write', jobs['propose']['permissions']['pull-requests'])
        self.assertNotIn('pull_request', workflow['on'])

# 板卡包 CI

[English](CI.md) · [首页](../README_ZH.md)

## 编译约定

[工作流](https://github.com/waveshareteam/waveshare_boards/blob/main/.github/workflows/ci.yml)
发现第一方板卡定义，并为每块选中的板卡编译 `ci/test_app`。
它不扫描上游板卡包，也不发布固件产物。

[版本清单](../ci/versions.json) 只固定一个通过全量验证的 ESP-IDF 正式版。
每次运行从组件库解析根清单允许的最低和最高稳定版 Board Manager，去重后分别编译。
当前最低版本为 **0.7.5**。组件库查询失败或任意目标生成、编译失败都会阻止检查通过。

每个 Board Manager 版本覆盖 39 个配置，包括 C5 1 个、C6 3 个、S3 13 个、P4 19 个和 S31 3 个。
[LCD-7C 和 LCD-7D](BOARDS_ZH.md#s31-touch-lcd-7c-与-7d) 分别编译。
CI 不验证两款板的 CH32V003 控制时序及实机功能。
S31 从 [v6.1.1 的支持目标列表](https://github.com/espressif/esp-idf/blob/v6.1.1/tools/idf_py_actions/constants.py)中即可找到。
所有目标使用相同的 ESP-IDF、Component Manager 和 esp-bmgr-assist，具体版本以清单为准。

Board Manager 0.7.5 可在托管安装、`components/` 本地克隆和清单 `override_path`
依赖三种形式下识别 `waveshare_boards`。集成测试使用覆盖依赖，不传 `-c` 参数。
组件包内采用 `boards/<完整型号>/`：本地扫描从应用的 `components/` 根目录开始，
再增加一层芯片目录会超过其三层搜索限制。详见[目录与源码依据](BOARDS_ZH.md)。

## 自动检测 ESP-IDF 正式版

[更新工作流](../.github/workflows/update-idf.yml) 在主仓库的 `main` 分支每天 UTC 02:23
检查一次，也可手动运行。它从[乐鑫发布列表](https://github.com/espressif/esp-idf/releases)
中按版本号选出最高的正式版，排除草稿、预发布版和旧分支的补丁回退。已有相同版本的 PR 时跳过。

工作流使用候选版本运行完整 CI。只有全部通过且 `main` 仍是验证过的提交时，才在独立分支
更新 `ci/versions.json` 并创建 PR。维护者审核后合并。发布流程和普通 PR 始终使用各自提交固定的版本。
如果新镜像不可用或依赖约束冲突，检查失败，原版本保持不变。需要时由维护者调整工具版本并重新验证。

## 变更路由

每个 PR 都运行轻量的元数据、单元测试、导航和打包检查。
`Board pack checks` 是可用于分支保护的固定汇总状态。

| 变更 | 板卡编译 |
| --- | --- |
| 根目录或嵌套 Markdown、文档图片 | 不编译 |
| Issue 表单、许可证、忽略规则 | 不编译 |
| 单个板卡目录内的文件 | 对应板卡 |
| 共享头文件 | 直接或间接引用的板卡。归属不明或全局使用时编译全部板卡 |
| 仅修改板包版本 | 不额外选择板卡 |
| CI 脚本、测试、工作流、根清单的其他改动或 CMake | 全部板卡 |
| 删除或重命名路径 | 检查变更前后的引用，编译仍存在的受影响板卡 |
| 固件文档、源码、二进制、归档 | 单独报告，不触发板卡编译 |
| 未识别的非文档输入 | 全部板卡，并报告路径供检查 |
| 空 Git 差异或无法读取差异 | 报错，不静默回退 |
| 手动或发布前验证 | 全部板卡 |

`ci/scripts/board_pack.py matrix` 写入 `matrix` 与 `has_builds` 输出，
编译任务直接使用这些输出。新提交会取消该 PR 的过时运行；发布运行串行执行，
不会因后续 PR 提交被取消。

`check_docs.py` 仅检查根目录和 docs 的双语配对、本地导航目标以及主页章节对称性，
不代表完整的 Markdown 所有权、锚点、同语言路由或隐私信息审计。
修改公开文档时仍需检查这些事项。

## 本地复现

将仓库克隆到 `waveshare_boards`，激活版本清单对应的 ESP-IDF 环境后在仓库根目录执行以下命令。

```bash
python -m pip install PyYAML==6.0.3 idf-component-manager==3.0.3 esp-bmgr-assist==0.8.3
python -m unittest discover -s ci/scripts -p 'test_*.py' -v
python ci/scripts/board_pack.py check
python scripts/update_supported_boards_table.py --check
python ci/scripts/check_docs.py
python ci/scripts/board_pack.py matrix --all
python ci/scripts/board_pack.py pin 0.7.5
idf.py -C ci/test_app bmgr -l
idf.py -C ci/test_app bmgr -b esp32_s3_touch_lcd_7
idf.py -C ci/test_app reconfigure
idf.py -C ci/test_app build
compote component pack --name waveshare_boards
```

每个 IDF / Board Manager 组合使用独立干净副本，避免生成组件、依赖锁和 sdkconfig 跨环境混用。
离线复现矩阵时，可在 matrix 命令末尾添加 `--bmgr 0.7.5`。
检查 PR 差异时，在完整 Git 历史下使用 `matrix --base origin/main`。
集成测试清单中的固定版本属于临时构建输入，只有主动调整基线时才提交其变化。

## 验证依据与边界

板卡配置取自对应产品示例及其实际驱动，版本差异和应用侧要求见[板卡说明](BOARDS_ZH.md)。
CI 验证板卡发现、生成代码和编译。显示、触控、供电、音频和网络仍需逐款上板测试。

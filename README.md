# Arcade-Fishing-Game-Source|街机捕鱼游戏源码
# 捕鱼游戏源码资料集 | Arcade Fishing Game Source & Architecture Notes (Cocos JS + C++)

**中文简体 · 中文繁體 · English** | 面向街机捕鱼玩法的客户端与服务端代码资料集，涵盖房间选择、炮台养成、Boss 战斗片段、JavaScript 配置、C++ 控制逻辑与二进制/MsgPack 通信协议文档。  
*An arcade fishing game reference & source snippet collection featuring Cocos/JavaScript turret configurations, C++ combat control files, and binary/MsgPack network protocol documentation.*

---

## 核心看点 / Highlights

- **街机捕鱼产品形态**：覆盖房间选择、快速开始、炮台养成、锻造与实时战斗场景展示。
- **炮台与数值配置**：公开炮台基础、等级、列表、皮肤及表情配置（如 `BYCannonConfig.js`、`BYCannonLevelConfig.js`、`BYEmojiConfig.js`），便于梳理成长字段与数值关系。
- **客户端与服务端协作**：`main.js`、`GameMonitor.js` 与 `.meta` 等客户端文件配合 `bombctrl.cpp`、`rb_ctrl.cpp`、`wctrl35.cpp`、`wctrlbaoshi.cpp` 等 C++ 控制片段，呈现前后端状态与战斗流转思路。
- **网络通信协议文档**：包含《客户端与服务器通信协议.md》与《服务器间通信协议.md》，说明固定包头、二进制字节流、MsgPack 包体与服务编号约定。
- **多语言与关联资料**：提供简体中文、繁體中文、English 说明及关联项目（`Fishing-Game-Art-Assets`、`Chess-and-Card-Game-Product-Design-Copy`）。

---
## 产品截图
<img width="1242" height="690" alt="88888" src="https://github.com/user-attachments/assets/bdc75bc8-cbe6-43d4-a35e-fe60ffb1687f" />
<img width="1244" height="699" alt="77777" src="https://github.com/user-attachments/assets/b92be9a8-8955-44b3-8267-ce9f87d043ae" />
<img width="1236" height="696" alt="9999" src="https://github.com/user-attachments/assets/0c1f0eb4-b0c9-4bf7-8a73-d63a42906983" />
<img width="1242" height="690" alt="6666" src="https://github.com/user-attachments/assets/0a7771c6-0dbe-4b37-bcf6-f30e01cdd765" />
<img width="1247" height="699" alt="5555" src="https://github.com/user-attachments/assets/dd6d3e28-2291-4334-b32a-19ed2fb2624e" />
<img width="1239" height="699" alt="4444" src="https://github.com/user-attachments/assets/c66e823d-67a5-41f9-86b7-1d70fa3ed084" />
<img width="1245" height="702" alt="3333" src="https://github.com/user-attachments/assets/9e3706de-949c-4489-9ed9-97f6f74810d1" />
<img width="1251" height="699" alt="2222" src="https://github.com/user-attachments/assets/ce2a04ba-2481-42bb-9257-109e08665bac" />
<img width="1251" height="690" alt="0000000" src="https://github.com/user-attachments/assets/94f5e9a0-cca0-4f7b-938a-94c9f340e3c4" />

##  📱 💰 获取源码 | Contact
📱 Telegram：@fox_lovemyself

📧 Email：lihongbo9414@gmail.com

## 下载与快速开始 / Download & Quick Start

### 1. 直接下载源码包（推荐 / Browser ZIP Download）

- **网页一键下载**：在仓库页面点击右上角绿色 **`<> Code`** → 选择 **`Download ZIP`** 即可下载完整资料包。
- **浏览器直链下载**：点击 [下载 Main 分支 ZIP](https://github.com/niubideren111/Fishing-Game-Source-Code/archive/refs/heads/main.zip)（若默认分支为 `master`，可将链接末尾改为 `/master.zip`）。

### 2. Git 克隆到本地 / Clone via Git

```bash
git clone [https://github.com/niubideren111/Fishing-Game-Source-Code.git](https://github.com/niubideren111/Fishing-Game-Source-Code.git)
cd Fishing-Game-Source-Code


### 游戏内容与体验维度 / Gameplay & Reference Scope
房间与入口：多个房间入口及快速开始路径，缩短进入对局的步骤。

炮台养成与锻造：炮台基础属性、等级提升、皮肤外观与锻造界面，形成阶段性成长目标。

战斗与 Boss / 特殊奖励：鱼群、炮弹命中反馈、大型 Boss 场景，以及炸弹、宝石等特殊奖励控制逻辑。

社交与排行：BYEmojiConfig.js 表情配置与排行榜相关表格/数据资料。

注：以上功能与体验描述基于公开截图与配置结构整理；实际手感、高并发性能与数值平衡需结合完整工程、依赖资源及真机/服务端联调验证。

###  核对方式与使用说明 / Verification & Guidelines
核对真实文件：结合截图与说明，直接打开对应的 .js、.cpp、.md 文件核对字段与逻辑。

检查运行前提：本仓库为代码片段、配置表、协议文档与截图资料集，并非可直接上线的完整游戏工程；本地运行或构建前请确认依赖、资源与环境配置是否齐全。

### 授权与合规：遵循仓库 LICENSE 许可；涉及商业素材、完整工程交付或线上运营，请遵守所在地区法律法规与平台规则，并取得相应书面授权。

关联项目 / Related Projects
Fishing-Game-Art-Assets

Chess-and-Card-Game-Product-Design-Copy

仓库主页：https://github.com/niubideren111/Fishing-Game-Source-Code

### 常见问题 / FAQ
Q：公开的客户端与服务端文件主要是什么语言？

A：公开配置与客户端逻辑文件主要为 JavaScript（配合 Cocos 客户端说明），服务端控制片段为 C++，协议以说明文档形式提供。

Q：研究炮台与通信协议建议先看哪些文件？

A：炮台部分先看 BYCannonConfig.js 与 BYCannonLevelConfig.js；通信部分直接阅读《客户端与服务器通信协议.md》和《服务器间通信协议.md》。

Q：有建议或问题如何交流？

A：欢迎通过本仓库的 Issues 提交说明或反馈。

### 免责声明 / Disclaimer
本仓库仅用于游戏开发技术学习、架构与配置研究及本地测试参考，不含任何资金结算或违规服务；公开内容以仓库实际文件与许可为准，不承诺搜索排名、直接上线或固定性能表现。

This repository is provided for game development study, architecture/config reference, and local testing only. Actual availability and behavior depend on the files and license in the repository.

# 信号灯下 · Signal Under Lights

Unreal Engine 5.8　/　C++　/　Windows　/　AI 辅助开发

雨夜的十字路口。玩家可以在街角取伞，等绿灯过街，也可以进店避雨。路灯、积水反光和雨声随街道状态变化。

![路口与商店](docs/shots/02_shop_front.png)

## 项目分工

本人负责场景设定、交互需求、美术方向与试玩验收。AI 协助制作灰盒、关卡布置脚本、C++ 功能代码和程序化雨声。

## 交互与状态

- [视线检测与交互](Source/SignalUnderLights/Interaction/SULInteractionComponent.cpp)　每帧检测当前目标，供界面显示提示。按 E 时再次检测，向此刻命中的对象发送交互请求。如果视线已离开伞架，就不会触发取伞。
- [世界状态](Source/SignalUnderLights/World/SULWorldStateSubsystem.cpp)　灯色和雨势改变时才广播事件。到达终点后记录原因和时间，重复进入只结算一次。
- [物品栏](Source/SignalUnderLights/Inventory/)　手持物品与三个背包格分开管理。
- [场景反馈](Source/SignalUnderLights/Feedback/)　雨丝使用实例化网格，雨声在运行时合成。水洼和地面反光响应天气与灯色。

![过街后的画面](docs/shots/05_ending_caption.png)

## 操作

| 按键 | 动作 |
| --- | --- |
| WASD、鼠标 | 移动、转向 |
| E | 与当前目标交互 |
| F | 开伞或收伞 |
| Esc | 暂停或继续 |
| Q | 暂停时退出 |

## 从源码运行

1. 安装 Unreal Engine 5.8 和相应的 Visual Studio C++ 开发工具。
2. 右键点击 [SignalUnderLights.uproject](SignalUnderLights.uproject)，生成 Visual Studio 工程文件。
3. 以 Development Editor、Win64 配置编译 SignalUnderLightsEditor，在编辑器中打开项目。
4. 打开关卡 Content/Maps/L_Intersection，点击 Play。

关卡和材质的编辑器生成脚本位于 [Scripts](Scripts/)。本项目范围为单个路口的交互原型。

## 第三方许可

Noto Sans SC 和 Noto Serif SC 使用 SIL Open Font License 1.1，许可文件见 [OFL.txt](Content/SUL/Fonts/OFL.txt)。

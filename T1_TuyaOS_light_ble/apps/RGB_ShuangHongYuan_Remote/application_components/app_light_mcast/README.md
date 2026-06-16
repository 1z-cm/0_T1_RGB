# app_light_mcast

# 灯光设备组播控制模块

## 概述
本模块为智能灯光设备的组播控制从机实现，提供组播协议适配、灯光控制数据解析等功能。适用于全彩灯、幻彩灯带等需要接收组播控制指令的智能照明设备。

## 功能特性
- 支持多种灯光产品类型（全彩调光/幻彩灯带）
- 自适应数据结构（根据编译配置自动切换）
- 组播控制指令解析与转发
- 灯光场景数据分段处理（幻彩灯带专用）

## 产品类型配置
```c
/* 编译时通过宏定义选择产品类型 */
#define LIGHT_PRRODUCT_DIMMER    // 全彩调光产品
// 或
#define LIGHT_PRRODUCT_PIXELS    // 幻彩像素灯带
```

## 数据结构

### `APP_LIG_MCAST_CTRL_T`
该结构体根据不同的灯光产品类型有不同的定义：
- **调光产品（`LIGHT_PRRODUCT_DIMMER` 被定义且为真）**：
  - 包含一个 `COLOR_HSV_T` 类型的成员 `color_hsv`，用于表示全彩颜色。
- **幻彩产品（`LIGHT_PRRODUCT_PIXELS` 被定义且为真）**：
  - 包含一个 `LIGHT_RGBCW_T` 类型的数组 `color_rgbcw`，数组长度为 `MCAST_SLAVE_SEGM_NUM`，用于存储幻彩颜色。
  - 包含一个 `UCHAR_T` 类型的成员 `segment_num`，用于表示分段 `segment_num`，用于表示分段数量。

### `APP_LIG_MCAST_FUN_CB`
- **类型**：函数指针类型。
- **入参**：`APP_LIG_MCAST_CTRL_T`结构体，包含了当前产品控制灯光的主要参数
- **说明**：定义了一个从设备控制回调函数类型，该回调函数接收一个 `APP_LIG_MCAST_CTRL_T` 类型的指针作为参数，入参为`APP_LIG_MCAST_CTRL_T`,返回值为 `VOID_T`。

## 函数声明
### `app_light_mcast_slave_init`
- **功能**：初始化灯光组播从设备功能。
- **说明**：检查设备rgb能力，注册底层组播回调函数，初始化tfm_mcast组播能力。
- **参数**：
  - `cb`：类型为 `APP_LIG_MCAST_FUN_CB` 的回调函数，用于处理组播控制数据。
- **返回值**：操作结果，类型为 `OPERATE_RET`。

## 数据解析流程

### 全彩调光模式(DIMMER)
DIMMER_SLAVE_MCAST_DATA_T解析流程：
1. 网络字节序转换：p_cntl_data->h = UNI_NTOHS(p_cntl_data->h)
2. 重复数据过滤：memcmp对比上次数据
3. HSV参数处理：
   - hue直接使用原始值（0-360°）
   - sat/v 值放大10倍（0-1000范围）
4. 开关状态联动：自动开启关闭的灯具

### 幻彩灯带模式(PIXELS)
PIXELS_SLAVE_MCAST_DATA_T数据解析流程：
1. 动态内存分配：根据color_num分配HSV数组内存
2. 颜色参数解析：
   - 每颜色6字节（hue:2B, sat:2B, val:2B）
3. 分段序列校验：
   - 检查color_serial有效性（1~color_num）
   - 限制最大分段数（MCAST_SLAVE_SEGM_NUM）
4. 色彩空间转换：
   tbs_light_hsv_convert_rgbcw()实现HSV到RGBW转换
5. 根据解析好的数据执行功能sg_mcast_param.cb(&pixels_mcast_ctrl_data),此回调函数由app_light_mcast_slave_init注册，回调函数中利用此数据控制灯光即可;

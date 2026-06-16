/**
* @file tbs_light_xy_tools.h
* @author www.tuya.com
* @brief svc_light_xy_tools module is used to 
* @version 0.1
* @date 2022-08-01
*
* @copyright Copyright (c) tuya.inc 2022
*
*/
 
#ifndef __TBS_LIGHT_XY_TOOLS_H__
#define __TBS_LIGHT_XY_TOOLS_H__
 
#include "tdu_light_types.h"

#ifdef __cplusplus
extern "C" {
#endif
 
/***********************************************************
*************************micro define***********************
***********************************************************/
 
/***********************************************************
***********************typedef define***********************
***********************************************************/
 
 extern  BOOL_T bulbHSV2xyYInt(
                        uint16_t   u16Hue,
                        uint8_t    u8Saturation,
                        uint8_t    u8Value,
                        uint16_t   *pu16x,
                        uint16_t   *pu16y,
                        uint8_t    *pu8Y);
extern void bulbCCT2xyYInt(
                        uint16_t    u16ColourTemperatureMired,
                        uint16_t    *pu16x,
                        uint16_t    *pu16y,
                        uint8_t     *pu8Y);
extern BOOL_T bulbxyY2HSVInt(
                        uint16_t   u16x,
                        uint16_t   u16y,
                        uint8_t    u8Y,
                        uint16_t   *pu16Hue,
                        uint8_t    *pu8Saturation,
                        uint8_t    *pu8Value);
extern void bulbxyY2CCTInt(
                        uint16_t    u16x,
                        uint16_t    u16y,
                        uint8_t     u8Y,
                        uint16_t    *pu16ColourTemperature);
extern BOOL_T bulbxyY2RGBInt(
          uint16_t  cX,
          uint16_t  cY,
          uint8_t   *pu8Red,
          uint8_t   *pu8Green,
          uint8_t   *pu8Blue) ;


extern void bulbRGB2xyYInt(  
                  uint8_t   fRed,
                  uint8_t   fGreen,
                  uint8_t   fBlue,
                  uint16_t  *pu16x,
                  uint16_t  *pu16y);

extern void bulbHSV2RGBFloat(
        float   fHue,
        float   fSaturation,
        float   fValue,
        float   *pfRed,
        float   *pfGreen,
        float   *pfBlue);
extern void bulbCCT2RGB(uint16_t u16ColourTemperatureMired,
                 uint8_t *fRed,
                 uint8_t *fGreen,
                 uint8_t *fBlue);
 
/***********************************************************
***********************variable define**********************
***********************************************************/
 
/***********************************************************
***********************function define**********************
***********************************************************/

extern void bulbColorControlMatricesInit(void);
 
#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TBS_LIGHT_XY_TOOLS_H__*/

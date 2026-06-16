/**
 * @file app_flash_reset_cnt.c
 * @author www.tuya.com
 * @brief app_flash_reset_cnt module is used to define reset cnt operate interface
 * @version 0.1
 * @date 2022-05-26
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)
#include "app_flash_reset_cnt.h"
#include "app_count_reset_times.h"

#if (DEV_POWER_ON_STORAGE_MODE == DEV_POWER_ON_STORAGE_RAW)
#include "tkl_flash.h"
#endif
/***********************************************************
*************************micro define***********************
***********************************************************/
/*raw flash*/
#define COUNT_FLASH_DATA_LEN                      1
#define COUNT_PARTINTION_SIZE                     0x2000
#define COUNT_PARTINTION_USEED_FLAG               0XA5

/*ufile*/
#define PWR_UF_NAME                               "pwr_cnt"
#define PWR_BUF_LEN                                10

/***********************************************************
***********************typedef define***********************
***********************************************************/
#if (DEV_POWER_ON_STORAGE_MODE == DEV_POWER_ON_STORAGE_RAW)
typedef struct {
    UCHAR_T use_flag;
    UCHAR_T data[COUNT_FLASH_DATA_LEN];
} COUNT_FLASH_DATA_T;

typedef struct {
    UINT_T  write_addr;
    UINT_T  read_addr;
    UCHAR_T init_flag;
} COUNT_FLASH_OP_T;
#endif

/***********************************************************
***********************variable define**********************
***********************************************************/
#if (DEV_POWER_ON_STORAGE_MODE == DEV_POWER_ON_STORAGE_RAW)
STATIC COUNT_FLASH_OP_T sg_count_flash_op = {0};
STATIC UINT_T sg_reset_cnt_start_addr = DEV_DEF_COUNT_RST_PARTINTION_START;
#endif

/***********************************************************
***********************function define**********************
***********************************************************/
#if (DEV_POWER_ON_STORAGE_MODE == DEV_POWER_ON_STORAGE_RAW)

STATIC VOID_T __app_reset_cnt_flash_init(VOID_T)
{
    UINT_T start_addr = sg_reset_cnt_start_addr;
    COUNT_FLASH_DATA_T flash_data_tmp = {0};
    UINT_T find_count = 0;
    UCHAR_T error_count = 0;
    UCHAR_T block_num = 0;
    UINT_T block_start_addr = 0;

    if (sg_count_flash_op.init_flag) {
        TAL_PR_ERR("Reset cnt flash addr not set!");
        return;
    }

    if (0 == sg_reset_cnt_start_addr) {
        return;
    }

    for (block_num = 0; block_num < 2; block_num++) {
        find_count = 0;
        block_start_addr = sg_reset_cnt_start_addr + (COUNT_PARTINTION_SIZE / 2) * block_num;
        start_addr = block_start_addr;
        for (;;) {
            /*是否超出该块内 最后一个数据的地址*/
            if (start_addr > (block_start_addr + (((COUNT_PARTINTION_SIZE / 2) / sizeof(COUNT_FLASH_DATA_T)) *
                                                  sizeof(COUNT_FLASH_DATA_T)))) {
                break;
            }

            tkl_flash_read(start_addr, (UCHAR_T *)&flash_data_tmp, sizeof(COUNT_FLASH_DATA_T));

            if (flash_data_tmp.use_flag == COUNT_PARTINTION_USEED_FLAG) {
                start_addr = start_addr + sizeof(COUNT_FLASH_DATA_T);
                find_count++;

                /*查找超时处理 单个扇区比遍历次数达到极限了*/
                if (find_count >= ((COUNT_PARTINTION_SIZE / 2) / sizeof(COUNT_FLASH_DATA_T))) {
                    error_count++;
                    TAL_PR_DEBUG("tuya_os_adapt_count_flash_Init Block%d None find blank", block_num);
                    break;
                }
            } else {
                /*写第二块区域时，如果当容量不够写两个数据，先擦除第一块，然后再写。此时掉电的话
                  第一块是空的 ，第二块有数据。此时需要遍历完第一快区域后，遍历第二块，找到当前写地址
                */
                if (start_addr == sg_reset_cnt_start_addr) {
                    tkl_flash_read(sg_reset_cnt_start_addr + (COUNT_PARTINTION_SIZE / 2), (UCHAR_T *)&flash_data_tmp,
                                   sizeof(COUNT_FLASH_DATA_T));
                    if (flash_data_tmp.use_flag == COUNT_PARTINTION_USEED_FLAG) {
                        block_num = 1;
                    } else {
                        block_num = 2;
                    }
                } else {
                    block_num = 2;
                }

                break;
            }
        }
    }

    /*如果两块都没有找到当前写地址*/
    if (error_count == 2) {
        tkl_flash_erase(sg_reset_cnt_start_addr, COUNT_PARTINTION_SIZE);
        start_addr = sg_reset_cnt_start_addr;
    }

    sg_count_flash_op.init_flag = 1;
    sg_count_flash_op.write_addr = start_addr;

    TAL_PR_DEBUG("reset_cnt write_addr :%x", sg_count_flash_op.write_addr);

    return;
}

/**
 * @brief     __app_flash_read_count
 *
 * @param[in]:  start_addr   起始地址
 * @param[out]: dst          存放读取数据的缓存 
 * 
 * 
 * @return      读取的数据长度
 */
STATIC INT_T __app_flash_read_count(UINT_T start_addr, OUT UCHAR_T *dst)
{
    COUNT_FLASH_DATA_T flash_data_tmp = {0};
    UINT_T ret = 0;

    sg_count_flash_op.read_addr = sg_count_flash_op.write_addr;

    if (sg_count_flash_op.read_addr == start_addr) {
        sg_count_flash_op.read_addr =
            (start_addr + COUNT_PARTINTION_SIZE / 2) +
            (((COUNT_PARTINTION_SIZE / 2) / sizeof(COUNT_FLASH_DATA_T)) - 1) * sizeof(COUNT_FLASH_DATA_T);

    } else if (sg_count_flash_op.read_addr == (start_addr + COUNT_PARTINTION_SIZE / 2)) {
        sg_count_flash_op.read_addr =
            start_addr +
            (((COUNT_PARTINTION_SIZE / 2) / sizeof(COUNT_FLASH_DATA_T)) - 1) * sizeof(COUNT_FLASH_DATA_T);
    } else {
        sg_count_flash_op.read_addr = sg_count_flash_op.read_addr - sizeof(COUNT_FLASH_DATA_T);
    }

    ret |= tkl_flash_read(sg_count_flash_op.read_addr, (UCHAR_T *)&flash_data_tmp, sizeof(COUNT_FLASH_DATA_T));
    if (OPRT_OK != ret) {
        return 0;
    }
    /*.....待续*/

    if (flash_data_tmp.use_flag == COUNT_PARTINTION_USEED_FLAG) {
        memcpy(dst, flash_data_tmp.data, COUNT_FLASH_DATA_LEN);
        return COUNT_FLASH_DATA_LEN;
    } else {
        return 0;
    }
}

/**
 * @brief write count data in flash
 *
 * @param[in]: start_addr   起始位置
 *             dst          写的目标数据缓存
 * 
 * @return     写入的数据长度
 */
STATIC INT_T __app_flash_write_count(UINT_T start_addr, UCHAR_T *dst)
{
    UINT_T after_write_add = 0;
    COUNT_FLASH_DATA_T flash_data_tmp = {0};
    UINT_T ret = 0;

    after_write_add = sg_count_flash_op.write_addr + sizeof(COUNT_FLASH_DATA_T);

    /*如果块容量 小于等于 两个数据容量，则采用另一块，并提前擦除另一块
     * 防止突然掉电，能否找到当前写地址
     */
    if ((after_write_add + sizeof(COUNT_FLASH_DATA_T)) >= (start_addr + COUNT_PARTINTION_SIZE) &&
        ((start_addr + COUNT_PARTINTION_SIZE) - after_write_add) > 0) {

        ret |= tkl_flash_erase(start_addr, COUNT_PARTINTION_SIZE / 2);

        TAL_PR_DEBUG("__app_flash_write_count u32eraseAddr :%x", start_addr);

    } else if ((after_write_add + sizeof(COUNT_FLASH_DATA_T)) >=
                (start_addr + COUNT_PARTINTION_SIZE / 2) &&
                sg_count_flash_op.write_addr < (start_addr + COUNT_PARTINTION_SIZE / 2 - sizeof(COUNT_FLASH_DATA_T))) {

        ret |= tkl_flash_erase(start_addr + COUNT_PARTINTION_SIZE / 2, COUNT_PARTINTION_SIZE / 2);

        TAL_PR_DEBUG("__app_flash_write_count u32eraseAddr :%x", start_addr + COUNT_PARTINTION_SIZE / 2);
    }

    if (after_write_add > (start_addr + COUNT_PARTINTION_SIZE)) {
        /*块B的容量不够，切换到块A上去写*/
        sg_count_flash_op.write_addr = start_addr;

        /*跳到A地址之前也要擦除一次，保证跳过去能写入成功*/
        tkl_flash_erase(start_addr, COUNT_PARTINTION_SIZE / 2);

        TAL_PR_DEBUG("__app_flash_write_count goto A");
    } else if (after_write_add > (start_addr + COUNT_PARTINTION_SIZE / 2) &&
               sg_count_flash_op.write_addr < (start_addr + COUNT_PARTINTION_SIZE / 2)) {

        /*块A的容量不够，切换到块B上去写*/
        sg_count_flash_op.write_addr = (start_addr + COUNT_PARTINTION_SIZE / 2);

        /*跳到B地址之前也要擦除一次，保证跳过去能写入成功*/
        tkl_flash_erase(start_addr + COUNT_PARTINTION_SIZE / 2, COUNT_PARTINTION_SIZE / 2);

        TAL_PR_DEBUG("__app_flash_write_count goto B");
    }

    /*写之前先读取下*/
    tkl_flash_read(sg_count_flash_op.write_addr, (UCHAR_T *)&flash_data_tmp, sizeof(COUNT_FLASH_DATA_T));

    if (0xFF != flash_data_tmp.use_flag) {

        /*数据乱了，电源问题等外部原因导致写出错，格式化整个存储区域重新开始*/
        sg_count_flash_op.init_flag = 0;

        ret |= tkl_flash_erase(start_addr, COUNT_PARTINTION_SIZE);

        TAL_PR_DEBUG("__app_flash_write_count-----> reset ret:%d", ret);

        return 0;

    } else {

        /*封装数据，写入到flash*/
        memset((UCHAR_T *)&flash_data_tmp, 0, sizeof(COUNT_FLASH_DATA_T));

        flash_data_tmp.use_flag = COUNT_PARTINTION_USEED_FLAG;

        memcpy(flash_data_tmp.data, dst, COUNT_FLASH_DATA_LEN);

        ret |= tkl_flash_write(sg_count_flash_op.write_addr, (UCHAR_T *)&flash_data_tmp, sizeof(COUNT_FLASH_DATA_T));

        sg_count_flash_op.write_addr = sg_count_flash_op.write_addr + sizeof(COUNT_FLASH_DATA_T);

        if (sg_count_flash_op.write_addr >= (start_addr + COUNT_PARTINTION_SIZE)) {
            sg_count_flash_op.write_addr = start_addr;
        }
    }

    if (OPRT_OK != ret) {
        return 0;
    } else {
        return COUNT_FLASH_DATA_LEN;
    }
}

/**
 * @brief set reset cnt save addr
 *
 * @param  addr   start addr
 * @return none
 */
VOID_T app_flash_reset_cnt_set_addr(UINT_T addr)
{
    sg_reset_cnt_start_addr = addr;
}

/**
 * @brief   从flash中读取设备的上下电次数
 *
 * @param   none 
 *
 * @return  上下电次数
 */
INT_T app_read_reset_num_in_flash(VOID_T)
{
    UCHAR_T tmp_data[COUNT_FLASH_DATA_LEN] = {0};

    if (0 == sg_reset_cnt_start_addr) {
        TAL_PR_ERR("Reset cnt flash addr not set!");
        return 0;
    }    

    /*是否初始化了,未初始化则执行初始化*/
    if (!sg_count_flash_op.init_flag) {
        __app_reset_cnt_flash_init();
    }

    if(COUNT_FLASH_DATA_LEN == __app_flash_read_count(sg_reset_cnt_start_addr, tmp_data)) {
        return tmp_data[0];
    }

    return 0;

}

/**
 * @brief     将上下电次数写入flash中
 *
 * @param[in] :  cnt    上下电次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_write_reset_num_in_flash(UINT8_T cnt)
{
    UINT8_T tmp_data[COUNT_FLASH_DATA_LEN] = {0};

    if (0 == sg_reset_cnt_start_addr) {
        TAL_PR_ERR("Reset cnt flash addr not set!");
        return 0;
    }    

    /*是否初始化了,未初始化则执行初始化*/
    if (!sg_count_flash_op.init_flag) {
        __app_reset_cnt_flash_init();
    }

    tmp_data[0] = cnt;

    if(COUNT_FLASH_DATA_LEN == __app_flash_write_count(sg_reset_cnt_start_addr, tmp_data)) {
        return OPRT_OK;
    }

    return OPRT_COM_ERROR;
}

#elif(DEV_POWER_ON_STORAGE_MODE == DEV_POWER_ON_STORAGE_UFILE)


/**
 * @brief 读取uf文件的字符串内容
 *
 * @param[in] data 存放读取的数据
 * @return 读取文件的长度，小于等于0为异常
 */
STATIC INT_T __rst_uf_file_read(OUT UCHAR_T *data)
{
    if (NULL == data) {
        return 0;
    }

    uFILE *fp = ufopen(PWR_UF_NAME, "r+");
    if (NULL == fp) {
        TAL_PR_ERR("uf file %s can't open and read data!", PWR_UF_NAME);
        return 0;
    }

    INT_T read_cnt = ufread(fp, data, PWR_BUF_LEN);

    OPERATE_RET op_ret = ufclose(fp);
    if (op_ret != OPRT_OK) {
        TAL_PR_ERR("ufclose err: %d!!!", op_ret);
        return 0;
    }

    return read_cnt;
}

STATIC OPERATE_RET __rst_uf_file_write(IN UCHAR_T *data)
{
    if (NULL == data) {
        return OPRT_INVALID_PARM;
    }

    uFILE *fp = ufopen(PWR_UF_NAME, "w+");
    if (NULL == fp) {
        TAL_PR_ERR("uf file %s can't open and write data!", PWR_UF_NAME);
        return OPRT_COM_ERROR;
    }

    UINT_T offset = ufseek(fp, 0, UF_SEEK_SET);
    if (offset != 0) {
        TAL_PR_ERR("uf file %s Set file offset to 0 error!", PWR_UF_NAME);
        goto UF_ERR;
    }

    UINT_T write_len = ufwrite(fp, data, PWR_BUF_LEN);
    if (write_len != PWR_BUF_LEN) {
        TAL_PR_ERR("uf file %s write data error!", PWR_UF_NAME);
        goto UF_ERR;
    }

    OPERATE_RET op_ret = ufclose(fp);
    if (op_ret != OPRT_OK) {
        TAL_PR_ERR("uf file %s close error!", PWR_UF_NAME);
    }

    return op_ret;

UF_ERR:
    op_ret = ufclose(fp);
    if (op_ret != OPRT_OK) {
        TAL_PR_ERR("uf file %s close error!", PWR_UF_NAME);
    }
    return OPRT_COM_ERROR;
}

/**
 * @brief 删除uf文件
 *
 * @return { OPRT_OK 代表成功。如果是其他错误码，请参考 tuya_error_code.h }
 */
STATIC OPERATE_RET __rst_uf_file_delete(VOID_T)
{
    return ufdelete(PWR_UF_NAME);
}

/**
 * @brief 从字符串解析第一个数值并返回
 *
 * @param[in] data 输入的字符串
 * @return 返回次数
 */
STATIC UCHAR_T __analyze_val_by_string(IN CHAR_T *data)
{
    UINT_T i;
    UINT_T val = 0;
    INT_T is_start = -2;

    for (i = 0; i < strlen(data); i++) {
        if (data[i] >= '0' && data[i] <= '9') {
            is_start = i;
            UCHAR_T temp = data[i] - '0';
            val = val * 10 + temp;
        } else {
            if (is_start >= 0) {
                return val;
            }
        }
    }
    return val;
}

/**
 * @brief 从uf中读取并解析上下电配网次数
 *
 * @return 从uf中读取次数
 */
UCHAR_T app_read_reset_num_in_flash(VOID)
{
    CHAR_T data[PWR_BUF_LEN] = {0};
    if (__rst_uf_file_read((UCHAR_T *)data) <= 0) {
        TAL_PR_NOTICE("read pwr data error! set read num is 0");
        return 0;
    }
    TAL_PR_NOTICE("read pwr uf data:%s", data);
    // sscanf(data, "{cnt=%d}", &cnt); // bk7231t不支持此函数
    return __analyze_val_by_string(data);
}

/**
 * @brief 组织成字符串写入uf中
 *
 * @param[in] cnt 写入的次数，如果是0，则直接删除
 * @return { OPRT_OK 代表成功。如果是其他错误码，请参考 tuya_error_code.h }
 */
OPERATE_RET app_write_reset_num_to_flash(IN UCHAR_T cnt)
{
    CHAR_T data[PWR_BUF_LEN] = {0};
    sprintf(data, "{cnt=%d}", cnt);
    TAL_PR_NOTICE("write pwr cnt:%s", data);

    return __rst_uf_file_write((UCHAR_T *)data);
}

#endif
#endif
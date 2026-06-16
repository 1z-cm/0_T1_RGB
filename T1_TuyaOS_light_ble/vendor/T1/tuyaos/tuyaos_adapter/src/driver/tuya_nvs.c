#include "tuya_nvs.h"
#include "tkl_flash.h"
#include "tkl_memory.h"
#include "tkl_system.h"
#include "tkl_mutex.h"
#include "tkl_output.h"

/*下面耗时情况均在少量log下测试*/
//整个block开机加载耗时大约26ms左右
//写入256字节过程不碎片整理下大约耗时18ms
//写入256字节过程存在碎片整理搬移情况下大约耗时26ms
//读取256字节大约耗时4ms

//block magic
#define NVS_BLOCK_MAGIC             0xAA55  

//block size
#define NVS_BLOCK_SIZE            4096

//item size
#define NVS_ITEM_TOTAL            126   //item number for a block
#define NVS_ITEM_SIZE             32

//bitmap
#define NVS_BITMAP_WRITE_BIT      8
#define NVS_BITMAP_BIT            2
#define NVS_BITMAP_ITEM_NUM_IN_BYTE (NVS_BITMAP_WRITE_BIT/NVS_BITMAP_BIT)
#define NVS_BITMAP_SIZE     (((NVS_ITEM_TOTAL*NVS_BITMAP_BIT)+7)/NVS_BITMAP_WRITE_BIT)

//addr start
#define NVS_BLOCK_HEAD_ADDR_START     0
#define NVS_BITMAP_ADDR_START         (NVS_BLOCK_HEAD_ADDR_START + 32)
#define NVS_ITEM_ADDR_START           (NVS_BITMAP_ADDR_START + 32)
#define NVS_ITEM_VALUE_ADDR_START     (24)

//block state (1byte)
#define NVS_BLOCK_STATE_UNINIT      0xFF    //未初始化态
#define NVS_BLOCK_STATE_EMPTY       (NVS_BLOCK_STATE_UNINIT & (~0x01))  //空的状态   1111 1110
#define NVS_BLOCK_STATE_ACTIVE      (NVS_BLOCK_STATE_EMPTY  & (~0x02))  //活跃状态   1111 1100
#define NVS_BLOCK_STATE_FULL        (NVS_BLOCK_STATE_ACTIVE & (~0x04))  //满的状态   1111 1000
#define NVS_BLOCK_STATE_DIRTY       (NVS_BLOCK_STATE_FULL   & (~0x08))  //脏的状态   1111 0000
#define NVS_BLOCK_STATE_BAD         (NVS_BLOCK_STATE_DIRTY  & (~0xFF))  //损坏坏状态 0000 0000

//item state(2bit)
#define NVS_ITEM_STATE_EMPTY        0x03    //空的
#define NVS_ITEM_STATE_WRITTEN      0x01    //写入
#define NVS_ITEM_STATE_DISCARD      0x00	//丢弃
#define NVS_ITEM_STATE              ((1<<NVS_BITMAP_BIT)-1)

//r/w (1byte)
#define NVS_BLOCK_TYPE   0xFF
#define NVS_BLOCK_TYPE_READ_ONLY  (NVS_BLOCK_TYPE & (~0x01))  //read only
#define NVS_BLOCK_TYPE_READ_WRITE (NVS_BLOCK_TYPE & (~0x04))  //read and write

//defrag
#define NVS_DEFRAG_START_TIME      5000     //碎片整理开始时间5s 
#define NVS_DEFRAG_THRESHOLD       50       //rang:0~100 碎片整理阈值(%) full block使用率小于这个%阈值时触发 
#define NVS_DEFRAG_WRITTEN_NUM (NVS_ITEM_TOTAL*NVS_DEFRAG_THRESHOLD/100) //written阈值(个数)

#pragma pack(1)

typedef struct{
  	USHORT_T block_magic;		//magic:不是此值为未初始化的block
    UCHAR_T  block_index;		//块序号
  	UCHAR_T  block_state;		//块状态
  	UCHAR_T  block_type;		//读写属性
  	UCHAR_T  reserve[27];		//保留
}NVS_BLOCK_HEAD_T;//块区头结构


typedef struct{
    UCHAR_T  count;			    //条目数量
    USHORT_T datasize;		    //数据长度
    UCHAR_T  data_checksum;     //数据校验
    CHAR_T 	 key[16];		    //key名称
    UCHAR_T  key_checksum;      //key名称checksum
    UCHAR_T  checksum;		    //条目头校验
    UCHAR_T  reserve[2];    //预留
    UCHAR_T  data[8];
}NVS_ITEM_HEAD_T;//条目头结构

typedef union{
    NVS_ITEM_HEAD_T item_head;   //head
    UCHAR_T data[NVS_ITEM_SIZE]; //value
}NVS_ITEM_T;//条目结构

#pragma pack()

typedef struct{
    UCHAR_T state;
    UCHAR_T idx;
    UCHAR_T type;
    UCHAR_T discard_item_num; //丢弃item个数
    UCHAR_T written_item_num;//已写入item个数
    UCHAR_T next_empty_pos;//可写入item位置
    UCHAR_T move_num;//搬移个数
    UCHAR_T bitmap[NVS_BITMAP_SIZE]; //bitmap
}NVS_BLOCK_INFO_T;//块区信息


typedef struct{
    BOOL_T init_flag;
    unsigned int start_addr;
    unsigned int end_addr;
    UCHAR_T     block_num;
    NVS_BLOCK_INFO_T *block_info;
}NVS_INFO_T;


typedef struct{
    BOOL_T last_save_kv_find;
    UCHAR_T last_save_kv_block;
    UCHAR_T last_save_kv_item;
    UCHAR_T *last_save_kv_value;
    NVS_ITEM_HEAD_T *last_save_kv_head;
}NVS_LAST_KV;//断电前最后一次写入的KV

typedef struct{
    BOOL_T find_flag;
    UCHAR_T block_idx;
    UCHAR_T item_idx;
    UCHAR_T item_count;
}NVS_ITEM_POS_T;//item 位置信息

typedef struct{
    UINT_T empty_cnt;
    UINT_T active_cnt;
    UINT_T full_cnt;
    UINT_T dirty_cnt;
    UINT_T bad_cnt;  
}TEST_BLOCK_USE;//block使用情况,测试用


TEST_BLOCK_USE *nvs_block_use_test;//统计block使用情况
TKL_MUTEX_HANDLE tuya_nvs_mutex;//读写擦互斥量
NVS_INFO_T  tuya_nvs_info = {0};//所有block信息
NVS_LAST_KV tuya_nvs_last_save_kv;//断电最后一次存储的数据
NVS_ITEM_POS_T tuya_nvs_old_kv_pos;//查找KV位置记录
UCHAR_T tuya_nvs_active_block_idx = 1;//active block轮询位置记录
UCHAR_T tuya_nvs_full_block_idx = 1;//full block轮询位置记录
UINT_T tuya_nvs_start_defrag_time = 0;//碎片整理计算开始时间
BOOL_T tuya_nvs_defrag_enable = FALSE;//碎片整理使能

//计算校验和
STATIC UCHAR_T __nvs_checksum(UCHAR_T *src, UINT_T len)
{
    UCHAR_T check_sum = 0; 

    while(len > 0){
        check_sum += *src++;
        len--;
    }
    return check_sum & 0xff;
}

//重置KV位置信息
STATIC VOID __nvs_kv_position_reset(VOID)
{
    tuya_nvs_old_kv_pos.find_flag = FALSE;
    tuya_nvs_old_kv_pos.block_idx = 0xFF;
    tuya_nvs_old_kv_pos.item_idx = 0XFF;
    tuya_nvs_old_kv_pos.item_count = 0;
}

STATIC UCHAR_T __nvs_active_block_get(VOID)
{
    return tuya_nvs_active_block_idx;
}

STATIC VOID __nvs_active_block_set(UCHAR_T idx)
{
    tuya_nvs_active_block_idx = idx;
}

STATIC UCHAR_T __nvs_full_block_get(VOID)
{
    return tuya_nvs_full_block_idx;
}

STATIC VOID __nvs_full_block_set(UCHAR_T idx)
{
    tuya_nvs_full_block_idx = idx;
}

//获取item的bitmap值(2bit)
STATIC OPERATE_RET __nvs_bitmap_status_get(UCHAR_T block_idx, UCHAR_T item_idx, UCHAR_T *status)
{
    if(status == NULL){
        return OPRT_COM_ERROR;
    }

    if(item_idx >=0 && item_idx<NVS_ITEM_TOTAL){
        UCHAR_T bitmap_byte = item_idx / NVS_BITMAP_ITEM_NUM_IN_BYTE;
        UCHAR_T offset = ((NVS_BITMAP_ITEM_NUM_IN_BYTE - 1) - (item_idx%NVS_BITMAP_ITEM_NUM_IN_BYTE)) * NVS_BITMAP_BIT;
        *status = ((tuya_nvs_info.block_info[block_idx].bitmap[bitmap_byte] >> offset) & NVS_ITEM_STATE);
        return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

//设置item的bitmap值(2bit)
STATIC OPERATE_RET __nvs_bitmap_status_set(UCHAR_T block_idx, UCHAR_T item_idx, UCHAR_T status)
{
    if(item_idx >=0 && item_idx<NVS_ITEM_TOTAL){
        UCHAR_T bitmap_byte = item_idx / NVS_BITMAP_ITEM_NUM_IN_BYTE;
        UCHAR_T offset = ((NVS_BITMAP_ITEM_NUM_IN_BYTE - 1) - (item_idx%NVS_BITMAP_ITEM_NUM_IN_BYTE)) * NVS_BITMAP_BIT;

        UCHAR_T value = status << offset;
        UCHAR_T reset = tuya_nvs_info.block_info[block_idx].bitmap[bitmap_byte] & ~(NVS_ITEM_STATE << offset);

        tuya_nvs_info.block_info[block_idx].bitmap[bitmap_byte] = reset | value;
        return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

//获取item所在的bitmap位置
STATIC UCHAR_T __nvs_bitmap_byte_idx_get(UCHAR_T item_idx)
{
    return item_idx / NVS_BITMAP_ITEM_NUM_IN_BYTE;
}

//获取item对应的butmap字节
STATIC UCHAR_T __nvs_bitmap_byte_get(UCHAR_T block_idx,UCHAR_T byte_idx)
{
    return tuya_nvs_info.block_info[block_idx].bitmap[byte_idx];
}

//单个item对应bitmap状态修改
//1.修改缓存bitmap  2.修改真实bitmap
STATIC OPERATE_RET __nvs_bitmap_modify(UCHAR_T block_idx, UCHAR_T item_idx, UCHAR_T new_status)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T byte_value = 0;
    UCHAR_T byte_idx = __nvs_bitmap_byte_idx_get(item_idx);

    ret = __nvs_bitmap_status_set(block_idx, item_idx, new_status);
    if(ret != OPRT_OK){
        tkl_log_output("bitmap status err1\r\n");
    }
    byte_value = __nvs_bitmap_byte_get(block_idx, byte_idx);
    ret = tkl_flash_write(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_BITMAP_ADDR_START+byte_idx, &byte_value, SIZEOF(UCHAR_T));
    if(ret != OPRT_OK){
        tkl_log_output("bitmap w err2\r\n");
    }
    return ret;
}



//单个item对应bitmap状态及block信息修改
STATIC OPERATE_RET __nvs_bitmap_and_info_modify(UCHAR_T block_idx, UCHAR_T item_idx, UCHAR_T new_status)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T old_status = 0;

    if(block_idx >= tuya_nvs_info.block_num && item_idx >= NVS_ITEM_TOTAL){
        return OPRT_COM_ERROR;
    }
//tkl_log_output("bitmap set blk=%d,item=%d\r\n",block_idx,item_idx);
    new_status = new_status & NVS_ITEM_STATE;
    __nvs_bitmap_status_get(block_idx, item_idx, &old_status);
    if(old_status == new_status){
        return OPRT_OK;
    }

    if(old_status == NVS_ITEM_STATE_EMPTY){
        if(new_status == NVS_ITEM_STATE_WRITTEN){
            tuya_nvs_info.block_info[block_idx].written_item_num++;
            tuya_nvs_info.block_info[block_idx].next_empty_pos++;
        }else if(old_status == NVS_ITEM_STATE_DISCARD){
            tuya_nvs_info.block_info[block_idx].discard_item_num++;
            tuya_nvs_info.block_info[block_idx].next_empty_pos++;
        }
    }else if(old_status == NVS_ITEM_STATE_WRITTEN){
        if(new_status == NVS_ITEM_STATE_DISCARD){
            tuya_nvs_info.block_info[block_idx].written_item_num--;
            tuya_nvs_info.block_info[block_idx].discard_item_num++;
        }else{
            //状态不可逆
            tkl_log_output("bitmap status err old:%02x,new:%02x\r\n",old_status,new_status);
            return OPRT_COM_ERROR;
        }
    }else{
        //状态不可逆
        tkl_log_output("bitmap status err old:%02x,new:%02x\r\n",old_status,new_status);
        return OPRT_COM_ERROR;
    }

    ret = __nvs_bitmap_modify(block_idx, item_idx, new_status);
    if(ret != OPRT_OK){
        tkl_log_output("bitmap w err\r\n");
    }
    return ret;
}


//多个item对应bitmap状态修改
STATIC OPERATE_RET __nvs_bitmap_multi_modify(UCHAR_T block_idx, UCHAR_T item_idx, UCHAR_T status, UCHAR_T count)
{
    UCHAR_T i = 0;
    OPERATE_RET ret = 0;
//tkl_log_output("bitmap set block_idx=%d, item_idx=%d,",block_idx,item_idx);    
//tkl_log_output(" count=%d, status=%x\r\n",count,status);
    for(i=0; i<count; i++){
        ret = __nvs_bitmap_and_info_modify(block_idx, item_idx+i, status);
        if(ret != OPRT_OK){
            break;
        }
    }
    return ret;
}


//读取一个item内容
STATIC OPERATE_RET __nvs_read_one_item(UCHAR_T block_idx, UCHAR_T item_idx, NVS_ITEM_T *item)
{
    OPERATE_RET ret = OPRT_OK;
    if(item == NULL){
        return OPRT_INVALID_PARM;
    }

    if((block_idx >= tuya_nvs_info.block_num) || (item_idx >= NVS_ITEM_TOTAL)){
        tkl_log_output("read item blk:%d,item=%d\r\n",block_idx,item_idx);
        return OPRT_INVALID_PARM;
    }

    ret = tkl_flash_read(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_ITEM_ADDR_START+item_idx*NVS_ITEM_SIZE, (UCHAR_T *)item, NVS_ITEM_SIZE);
    if(ret != OPRT_OK){
        tkl_log_output("item read err blk:%d,item:\r\n", block_idx, item_idx);
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}


//写入一个item内容
STATIC OPERATE_RET __nvs_write_one_item(UCHAR_T block_idx, UCHAR_T item_idx, NVS_ITEM_T item)
{
    OPERATE_RET ret = OPRT_OK;
    if((block_idx >= tuya_nvs_info.block_num) || (item_idx >= NVS_ITEM_TOTAL)){
        return OPRT_INVALID_PARM;
    }

    ret = tkl_flash_write(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_ITEM_ADDR_START+item_idx*NVS_ITEM_SIZE, (UCHAR_T *)&item, NVS_ITEM_SIZE);
    if(ret != OPRT_OK){
        tkl_log_output("item write err blk:%d,item:%d\r\n", block_idx, item_idx);
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}




//block init
STATIC OPERATE_RET __nvs_block_initialize(UCHAR_T block_idx, NVS_BLOCK_HEAD_T head)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    if(block_idx >= tuya_nvs_info.block_num){
        return OPRT_COM_ERROR;
    }
    tuya_nvs_info.block_info[block_idx].state = head.block_state;
    tuya_nvs_info.block_info[block_idx].idx   = block_idx;
    tuya_nvs_info.block_info[block_idx].type  = head.block_type;
    tuya_nvs_info.block_info[block_idx].discard_item_num = 0;
    tuya_nvs_info.block_info[block_idx].written_item_num = 0;
    tuya_nvs_info.block_info[block_idx].next_empty_pos   = 0;
    tuya_nvs_info.block_info[block_idx].move_num         = 0;
    memset(tuya_nvs_info.block_info[block_idx].bitmap, 0xFF, NVS_BITMAP_SIZE);
// tkl_log_output("blk:%d state=%x,init\r\n", block_idx,head.block_state);
    //读取bitmap
    ret = tkl_flash_read(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_BITMAP_ADDR_START, tuya_nvs_info.block_info[block_idx].bitmap, NVS_BITMAP_SIZE);
    if(ret != OPRT_OK){
       tkl_log_output("blk bitmap load err\r\n");
    }
    return ret;    
}


//擦除一个block
STATIC OPERATE_RET __nvs_block_erase(UCHAR_T block_idx)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    NVS_BLOCK_HEAD_T item;

    if(block_idx >= tuya_nvs_info.block_num){
        return OPRT_COM_ERROR;
    }
    ret = tkl_flash_erase(tuya_nvs_info.start_addr + block_idx * NVS_BLOCK_SIZE, NVS_BLOCK_SIZE);
    if(ret == OPRT_OK){
        tuya_nvs_info.block_info[block_idx].state = NVS_BLOCK_STATE_UNINIT;
        tuya_nvs_info.block_info[block_idx].idx   = block_idx;
        tuya_nvs_info.block_info[block_idx].type  = 0xFF; 
        tuya_nvs_info.block_info[block_idx].discard_item_num = 0;
        tuya_nvs_info.block_info[block_idx].written_item_num = 0;
        tuya_nvs_info.block_info[block_idx].next_empty_pos   = 0;
        tuya_nvs_info.block_info[block_idx].move_num         = 0;
        memset(tuya_nvs_info.block_info[block_idx].bitmap, 0xFF, NVS_BITMAP_SIZE);
        //写入block head
        memset(&item, 0xFF, NVS_ITEM_SIZE);
        item.block_magic = NVS_BLOCK_MAGIC;
        item.block_index = block_idx;
        item.block_state = NVS_BLOCK_STATE_EMPTY;
        if(block_idx == 0){
            item.block_type = NVS_BLOCK_TYPE_READ_ONLY;
        }else{
            item.block_type = NVS_BLOCK_TYPE_READ_WRITE;
        }
        ret = tkl_flash_write(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_BLOCK_HEAD_ADDR_START, (UCHAR_T *)&item, NVS_ITEM_SIZE);
        if(ret != OPRT_OK){
            tkl_log_output("head w err blk:%d\r\n", block_idx);
            return OPRT_COM_ERROR;
        }
        tuya_nvs_info.block_info[block_idx].state = item.block_state;
        tuya_nvs_info.block_info[block_idx].type  = item.block_type;
    }else{
        tkl_log_output("blk:%d erase err\r\n",block_idx);
    }
    return ret;
}


//查找特定状态的 block
STATIC BOOL_T __nvs_find_block(UCHAR_T state, UCHAR_T *block_idx)
{
    UCHAR_T idx = 1;//跳过只读区
    UCHAR_T count = tuya_nvs_info.block_num - 1;
    if(block_idx == NULL){
        return FALSE;
    }
    state = state & 0xff;
    //从上次位置继续查找
    if(NVS_BLOCK_STATE_EMPTY == state){
        idx = __nvs_active_block_get();
    }else if(NVS_BLOCK_STATE_FULL == state){
        idx = __nvs_full_block_get();
    }
// tkl_log_output("find state:%x,start_idx=%d\r\n",state,idx);
    while(count--){
        idx = idx>=tuya_nvs_info.block_num? 1:idx;
        if(tuya_nvs_info.block_info[idx].state == state){
// tkl_log_output("info[idx=%d].state=%x\r\n",idx,tuya_nvs_info.block_info[idx].state);
            *block_idx = tuya_nvs_info.block_info[idx].idx;
            return TRUE;
        }
        ++idx;
    }
    return FALSE;
}



//更新block状态
STATIC OPERATE_RET __nvs_update_block_status(UCHAR_T block_idx, UCHAR_T state)
{
    OPERATE_RET ret = OPRT_OK;
    NVS_BLOCK_HEAD_T head;

    if(block_idx >= tuya_nvs_info.block_num){
        return OPRT_COM_ERROR;
    }
    memset(&head, 0xFF, 32);
    ret = tkl_flash_read(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_BLOCK_HEAD_ADDR_START, (UCHAR_T *)&head, SIZEOF(NVS_BLOCK_HEAD_T));
    if(ret != OPRT_OK){
        return ret;
    }
    tkl_log_output("block_idx %d ,old blk state:%x\r\n",block_idx,head.block_state);
    tkl_log_output("new blk state:%x\r\n",state);
    head.block_state = state & 0xFF;

    ret = tkl_flash_write(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_BLOCK_HEAD_ADDR_START, (UCHAR_T *)&head, SIZEOF(NVS_BLOCK_HEAD_T));
    if(ret != OPRT_OK){
        return ret;
    }
    tuya_nvs_info.block_info[block_idx].state  = state & 0xFF;


//Statistical block info test
if((state&0xff) == NVS_BLOCK_STATE_EMPTY){
    nvs_block_use_test[block_idx].empty_cnt++;
}else if((state&0xff) == NVS_BLOCK_STATE_ACTIVE){
    nvs_block_use_test[block_idx].active_cnt++; 
}else if((state&0xff) == NVS_BLOCK_STATE_FULL){
    nvs_block_use_test[block_idx].full_cnt++; 
}else if((state&0xff) == NVS_BLOCK_STATE_DIRTY){
    nvs_block_use_test[block_idx].dirty_cnt++; 
}else if((state&0xff) == NVS_BLOCK_STATE_BAD){
    nvs_block_use_test[block_idx].bad_cnt++; 
}
    return OPRT_OK;
}


//查找active block 最后一次存储的KV
STATIC OPERATE_RET __nvs_find_last_save_kv(VOID)
{
    int i = 0, j = 0;
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T active_block = 0xFF;
    UCHAR_T item_status = 0;
    UCHAR_T written_num = 0, discard_num = 0, empty_pos = 0;

    if(__nvs_find_block(NVS_BLOCK_STATE_ACTIVE, &active_block) == FALSE){
        return OPRT_OK;
    }
// tkl_log_output("find active blk:%d\r\n",active_block);

    if(active_block >= tuya_nvs_info.block_num){
        return OPRT_COM_ERROR;
    }
// tkl_log_output("active bitmap:\r\n");
// for(k=0;k<32;k++){
// if(k%16 == 0){
//     tkl_log_output("\r\n");
// }
// tkl_log_output("%02x ",tuya_nvs_info.block_info[active_block].bitmap[k]);
// }
// tkl_log_output("\r\n");

    //1:分析bitmap 找到第一个empty
    for(i=0; i<NVS_ITEM_TOTAL; i++){
        ret = __nvs_bitmap_status_get(active_block, i, &item_status);
        if(ret != OPRT_OK){
            tkl_log_output("nvs get bitmap status err\r\n");
        }

        if(item_status == NVS_ITEM_STATE_WRITTEN){
            written_num++;
        }else if(item_status == NVS_ITEM_STATE_DISCARD){
            discard_num++;
        }else if(item_status == NVS_ITEM_STATE_EMPTY){
            empty_pos = i;
            break;
        }
        empty_pos = written_num + discard_num;
    }
    
    //2.确认empty位置
    UINT32_T temp = 0;
    for(i=empty_pos; i<NVS_ITEM_TOTAL; i++){
        ret = tkl_flash_read(tuya_nvs_info.start_addr+(active_block*NVS_BLOCK_SIZE)+NVS_ITEM_ADDR_START+i*NVS_ITEM_SIZE, (UCHAR_T *)&temp, 4);
        if(ret != OPRT_OK){
            return OPRT_COM_ERROR;
        }
        if(temp != 0xffffffff){
            empty_pos++;
        }
    }
// tkl_log_output("active discard=%d\r\n",discard_num);
// tkl_log_output("active written=%d\r\n",written_num);
// tkl_log_output("empty_pos=%d\r\n",empty_pos);
    //遍历查找最后一次存储的KV
    UCHAR_T item_count = 0;
    NVS_ITEM_T item;
    for(i=0; i<empty_pos; i=i+item_count){
        item_count = 1;
        __nvs_bitmap_status_get(active_block, i, &item_status);
        //skip discard item
        if(item_status == NVS_ITEM_STATE_DISCARD){
            continue;
        }
        memset(&item, 0xFF, SIZEOF(NVS_ITEM_T));
        //read written item
        ret = __nvs_read_one_item(active_block, i, &item);
        if(ret != OPRT_OK){
            tkl_log_output("find last KV err blk:%d\r\n", active_block);
            return OPRT_COM_ERROR;
        }

        if(item.item_head.checksum != __nvs_checksum(item.data, 21)){
            tkl_log_output("last KV check err idx=%d\r\n",i);
            continue;
        }

        tuya_nvs_last_save_kv.last_save_kv_find = TRUE;
        tuya_nvs_last_save_kv.last_save_kv_item = i;
        tuya_nvs_last_save_kv.last_save_kv_block = active_block;

        //位置变为下一对KV
        item_count = item.item_head.count;

        //检查KV与bitmap是否对应
        for(j=i; j<i+item_count; j++){
            ret = __nvs_bitmap_status_get(active_block, j, &item_status);
            if(ret != OPRT_OK){
                tkl_log_output("find last KV get bitmap status err\r\n");
            }
            if(item_status != NVS_ITEM_STATE_WRITTEN){
                tkl_log_output("last kv count err\r\n");
                tuya_nvs_last_save_kv.last_save_kv_find = FALSE;
                tuya_nvs_last_save_kv.last_save_kv_item = 0xFF;
                tuya_nvs_last_save_kv.last_save_kv_block = 0xFF;
                break;
            }
        }   
    }

    //存在断电前最后一对KV
    if(tuya_nvs_last_save_kv.last_save_kv_find == TRUE){
        memset(&item, 0xFF, SIZEOF(NVS_ITEM_T));
        ret = __nvs_read_one_item(active_block, tuya_nvs_last_save_kv.last_save_kv_item, &item);
        if(ret != OPRT_OK){
            tkl_log_output("read last KV err ret=%d\r\n", ret);
            return OPRT_COM_ERROR;
        }

// tkl_log_output("last KV head:\r\n");
// for(k=0;k<32;k++){
// if(k%16 == 0){
//     tkl_log_output("\r\n");
// }
// tkl_log_output("%02x ",item.data[k]);
// }
// tkl_log_output("\r\n");

        if(item.item_head.checksum == __nvs_checksum(item.data, 21)){
            //检查数据大小
            if(item.item_head.datasize < (item.item_head.count * NVS_ITEM_SIZE)){
                tuya_nvs_last_save_kv.last_save_kv_value = (UCHAR_T *)tkl_system_malloc(item.item_head.datasize);
                if(tuya_nvs_last_save_kv.last_save_kv_value != NULL){
                    //读取KV-value
                    ret = tkl_flash_read(tuya_nvs_info.start_addr+(active_block*NVS_BLOCK_SIZE)+NVS_ITEM_ADDR_START+tuya_nvs_last_save_kv.last_save_kv_item*NVS_ITEM_SIZE+NVS_ITEM_VALUE_ADDR_START, tuya_nvs_last_save_kv.last_save_kv_value, item.item_head.datasize);
                    if(ret != OPRT_OK){
                        tkl_log_output("item read err blk:%d,item:\r\n", active_block, tuya_nvs_last_save_kv.last_save_kv_item);
                        tkl_system_free(tuya_nvs_last_save_kv.last_save_kv_value);
                        tuya_nvs_last_save_kv.last_save_kv_value = NULL;
                        return OPRT_COM_ERROR;
                    }
// tkl_log_output("last value data:\r\n");
// for(k=0;k<item.item_head.datasize;k++){
// if(k%16 == 0){
//     tkl_log_output("\r\n");
// }
// tkl_log_output("%02x ",tuya_nvs_last_save_kv.last_save_kv_value[k]);
// }
// tkl_log_output("last KV data check1=%d,chec2=%d\r\n",__nvs_checksum(tuya_nvs_last_save_kv.last_save_kv_value, item.item_head.datasize),item.item_head.data_checksum);
                    //校验数据checksum
                    if(item.item_head.data_checksum == __nvs_checksum(tuya_nvs_last_save_kv.last_save_kv_value, item.item_head.datasize)){
                        tuya_nvs_last_save_kv.last_save_kv_head = tkl_system_malloc(SIZEOF(NVS_ITEM_HEAD_T));
                        if(tuya_nvs_last_save_kv.last_save_kv_head == NULL){
                            tkl_system_free(tuya_nvs_last_save_kv.last_save_kv_value);
                            tuya_nvs_last_save_kv.last_save_kv_value = NULL;
                            return OPRT_MALLOC_FAILED;
                        }
                        memcpy(tuya_nvs_last_save_kv.last_save_kv_head, &item, SIZEOF(NVS_ITEM_HEAD_T));
                    }else{
                        //数据校验失败,丢弃断电前最后一对KV
                        tkl_log_output("last KV-value data err\r\n");
                        for(i=0; i<item.item_head.count; i++){
                            tkl_log_output("discard item idx=%d\r\n",tuya_nvs_last_save_kv.last_save_kv_item+i);
                            __nvs_bitmap_modify(tuya_nvs_last_save_kv.last_save_kv_block, tuya_nvs_last_save_kv.last_save_kv_item+i, NVS_ITEM_STATE_DISCARD);
                        }
                        tuya_nvs_last_save_kv.last_save_kv_find = FALSE;
                        tuya_nvs_last_save_kv.last_save_kv_item = 0xFF;
                        tuya_nvs_last_save_kv.last_save_kv_block = 0xFF;
                        
                    }
                    tkl_system_free(tuya_nvs_last_save_kv.last_save_kv_value);
                    tuya_nvs_last_save_kv.last_save_kv_value = NULL;
                }
            }
        }
    }
//tkl_log_output("last_save_kv_find=%d\r\n",tuya_nvs_last_save_kv.last_save_kv_find);
    return OPRT_OK;
}


//加载item
STATIC OPERATE_RET __nvs_item_load(UCHAR_T block_idx)
{   
    int item_idx = 0, i=0;
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T item_status = 0;
    //block_idx 范围限定
    if(block_idx >= tuya_nvs_info.block_num){
        return OPRT_COM_ERROR;
    }
// tkl_log_output("load item blk:%d\r\n",block_idx);
// tkl_log_output("bitmap:\r\n");
// for(k=0;k<32;k++){
// if(k%16 == 0){
//     tkl_log_output("\r\n");
// }
// tkl_log_output("%02x ",tuya_nvs_info.block_info[block_idx].bitmap[k]);
// }
// tkl_log_output("\r\n");

    // tkl_log_output("discard1=%d\r\n",tuya_nvs_info.block_info[block_idx].discard_item_num);
    // tkl_log_output("write1=%d\r\n",tuya_nvs_info.block_info[block_idx].written_item_num);
    // tkl_log_output("empty1=%d\r\n",tuya_nvs_info.block_info[block_idx].next_empty_pos);
    //1:分析bitmap 记录written/erase个数,找到第一个empty
    for(item_idx=0; item_idx<NVS_ITEM_TOTAL; item_idx++){
        ret = __nvs_bitmap_status_get(block_idx, item_idx, &item_status);
        if(ret != OPRT_OK){
            tkl_log_output("nvs get bitmap status err\r\n");
        }
//tkl_log_output("item_idx=%d, item_status=%x\r\n",item_idx,item_status);

        if(item_status == NVS_ITEM_STATE_WRITTEN){
            tuya_nvs_info.block_info[block_idx].written_item_num++;
        }else if(item_status == NVS_ITEM_STATE_DISCARD){
            tuya_nvs_info.block_info[block_idx].discard_item_num++;
        }else if(item_status == NVS_ITEM_STATE_EMPTY){
            tuya_nvs_info.block_info[block_idx].next_empty_pos = item_idx;
            //tkl_log_output("bitmap break blk:%d\r\n",block_idx);
            break;
        }
        tuya_nvs_info.block_info[block_idx].next_empty_pos = tuya_nvs_info.block_info[block_idx].written_item_num + tuya_nvs_info.block_info[block_idx].discard_item_num;
    }
// tkl_log_output("discard2=%d\r\n",tuya_nvs_info.block_info[block_idx].discard_item_num);
// tkl_log_output("write2=%d\r\n",tuya_nvs_info.block_info[block_idx].written_item_num);
// tkl_log_output("empty2=%d\r\n",tuya_nvs_info.block_info[block_idx].next_empty_pos);
    //分析找到的第一个空item到block结束的所有item是否真空
    UINT32_T temp[8] = {0};
    UINT32_T _cmp = 0xffffffff;
    for(item_idx=tuya_nvs_info.block_info[block_idx].next_empty_pos; item_idx<NVS_ITEM_TOTAL; item_idx++){
        ret = tkl_flash_read(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE)+NVS_ITEM_ADDR_START+item_idx*NVS_ITEM_SIZE, (UCHAR_T *)&temp, 8*4);
        if(ret != OPRT_OK){
            return OPRT_COM_ERROR;
        }
        for(i=0; i<8; i++){
            if(memcmp(&temp[i], &_cmp, 4) != 0){
                __nvs_bitmap_status_get(block_idx, item_idx, &item_status);
                ret = __nvs_bitmap_modify(block_idx, item_idx, NVS_ITEM_STATE_DISCARD);
                if(ret != OPRT_OK){
                    tkl_log_output("nvs set bitmap status err\r\n");
                    return OPRT_COM_ERROR;
                } 
                tuya_nvs_info.block_info[block_idx].discard_item_num++;
                tuya_nvs_info.block_info[block_idx].next_empty_pos++;
    // tkl_log_output("item_idx=%d,written=%d\r\n",item_idx,tuya_nvs_info.block_info[block_idx].written_item_num);
    // tkl_log_output("left no empty discard=%d,next_empty_pos=%d\r\n",tuya_nvs_info.block_info[block_idx].discard_item_num,tuya_nvs_info.block_info[block_idx].next_empty_pos);
                if(item_status == NVS_ITEM_STATE_WRITTEN){
                    tuya_nvs_info.block_info[block_idx].written_item_num--;
                }
                break;
            }
        }
//         if(temp != 0xffffffff){
//             __nvs_bitmap_status_get(block_idx, item_idx, &item_status);
//             ret = __nvs_bitmap_modify(block_idx, item_idx, NVS_ITEM_STATE_DISCARD);
//             if(ret != OPRT_OK){
//                 tkl_log_output("nvs set bitmap status err\r\n");
//                 return OPRT_COM_ERROR;
//             } 
//             tuya_nvs_info.block_info[block_idx].discard_item_num++;
//             tuya_nvs_info.block_info[block_idx].next_empty_pos++;
// // tkl_log_output("item_idx=%d,written=%d\r\n",item_idx,tuya_nvs_info.block_info[block_idx].written_item_num);
// // tkl_log_output("left no empty discard=%d,next_empty_pos=%d\r\n",tuya_nvs_info.block_info[block_idx].discard_item_num,tuya_nvs_info.block_info[block_idx].next_empty_pos);
//             if(item_status == NVS_ITEM_STATE_WRITTEN){
//                 tuya_nvs_info.block_info[block_idx].written_item_num--;
//             }
//         }
    }
    
    UCHAR_T first_empty_item = tuya_nvs_info.block_info[block_idx].next_empty_pos;
    UCHAR_T item_count = 0;
    NVS_ITEM_T item_content;
    BOOL_T item_is_discard = FALSE;
    if(first_empty_item >= NVS_ITEM_TOTAL){
        first_empty_item = NVS_ITEM_TOTAL;
    }
    tkl_log_output("first_empty_item=%d\r\n",first_empty_item);
    //2:遍历 0 ~ 第一个empty item,分析数据内容
    for(item_idx=0; item_idx<first_empty_item; item_idx=item_idx+item_count){
        item_count = 1;
        __nvs_bitmap_status_get(block_idx, item_idx, &item_status);
        //skip discard item
        if(item_status == NVS_ITEM_STATE_DISCARD){
            continue;
        }
        memset(&item_content, 0xFF, SIZEOF(NVS_ITEM_T));
        //read written item
        ret = __nvs_read_one_item(block_idx, item_idx, &item_content);
        if(ret != OPRT_OK){
            tkl_log_output("item load err blk:%d\r\n", block_idx);
            return OPRT_COM_ERROR;
        }
// tkl_log_output("item head:\r\n");
// for(k=0;k<32;k++){
//     if(k%16 == 0){
//         tkl_log_output("\r\n");
//     }
//     tkl_log_output("%02x ",item_content.data[k]);
// }
// tkl_log_output("\r\n");

// tkl_log_output("item_idx=%d,item_content.item_head.count=%d\r\n",item_idx,item_content.item_head.count);
        //chceksum ERR
        if(item_content.item_head.checksum != __nvs_checksum(item_content.data, 21)){
            //校验 KV头 checksum 失败
            //标记 discard
            tkl_log_output("read_check=%x, cal_check=%x err\r\n",item_content.item_head.checksum, __nvs_checksum(item_content.data, 21));
            __nvs_bitmap_and_info_modify(block_idx, item_idx, NVS_ITEM_STATE_DISCARD);
            continue;
        }

        //比对最后一次KV是否已经存在
        if(tuya_nvs_last_save_kv.last_save_kv_find == TRUE){
            if(tuya_nvs_info.block_info[block_idx].state == NVS_BLOCK_STATE_ACTIVE){
                if(tuya_nvs_last_save_kv.last_save_kv_item != item_idx){
                    //active block 当前的KV与最后断电的不是同一个
                    if(item_content.item_head.key_checksum == tuya_nvs_last_save_kv.last_save_kv_head->key_checksum){
                        if(memcmp(item_content.item_head.key, tuya_nvs_last_save_kv.last_save_kv_head->key, 16) == 0){
                            //存在key与断电最后一次保存的相同,丢弃旧KV
                            item_is_discard = TRUE;
                            tkl_log_output("discard old KV in active\r\n");
                        }
                    }
                }
            }else{
                if(item_content.item_head.key_checksum == tuya_nvs_last_save_kv.last_save_kv_head->key_checksum){
                    if(memcmp(item_content.item_head.key, tuya_nvs_last_save_kv.last_save_kv_head->key, 16) == 0){
                        //存在key与断电最后一次保存的相同,丢弃旧KV
                        item_is_discard = TRUE;
                        tkl_log_output("discard old KV in other\r\n");
                    }
                }
            }
        }
        
        //位置变为下一对KV
        item_count = item_content.item_head.count;

        //检查KV与bitmap是否对应
        for(i=item_idx; i<item_idx+item_count; i++){
            ret = __nvs_bitmap_status_get(block_idx, i, &item_status);
            if(ret != OPRT_OK){
                tkl_log_output("nvs get bitmap status err\r\n");
            }
            if(item_status != NVS_ITEM_STATE_WRITTEN){
                tkl_log_output("kv count err count_id=%d,item_status=%d\r\n",i,item_status);
                item_is_discard = TRUE;
                break;
            }
        }

        if(item_is_discard == TRUE){
            tkl_log_output("item_is_discard = TRUE\r\n");
            //KV数据与bitmap对应出错, 丢弃全部count数据
            item_is_discard = FALSE;
            __nvs_bitmap_multi_modify(block_idx, item_idx, NVS_ITEM_STATE_DISCARD, item_count);//lxj debug
        }
    }

    return OPRT_OK;
}





//加载block
STATIC OPERATE_RET __nvs_block_load(VOID)
{
    OPERATE_RET ret = OPRT_OK;
    int i = 0;

    ret = __nvs_find_last_save_kv();
    if(ret != OPRT_OK){
        tkl_log_output("find last save kv err\r\n");
        return OPRT_COM_ERROR;
    }

    for(i=0; i<tuya_nvs_info.block_num ;i++){
        //加载分析剩余的block
        switch(tuya_nvs_info.block_info[i].state & 0xFF){
            case NVS_BLOCK_STATE_UNINIT:
                break;
            case NVS_BLOCK_STATE_EMPTY:
            case NVS_BLOCK_STATE_ACTIVE:
            case NVS_BLOCK_STATE_FULL:
                ret = __nvs_item_load(i);
                if(ret != OPRT_OK){
                    return OPRT_COM_ERROR;
                }
                break;
            case NVS_BLOCK_STATE_DIRTY:
            case NVS_BLOCK_STATE_BAD:
                break;
            default:
                break;
    
        }
    }
    return OPRT_OK;
}



//加载block信息
STATIC OPERATE_RET __nvs_block_head_load(UCHAR_T block_idx)
{
    OPERATE_RET ret = OPRT_OK;
    NVS_BLOCK_HEAD_T block_head;

    memset(&block_head, 0xFF, 32);
    ret = tkl_flash_read(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE), (UCHAR_T *)&block_head, SIZEOF(NVS_BLOCK_HEAD_T));
    if(ret != OPRT_OK){
        return ret;
    }
// tkl_log_output("blk:%d magic:%x\r\n", block_idx, block_head.block_magic);

    //magic check
    if(block_head.block_magic != NVS_BLOCK_MAGIC){
        //block magic err, erase block
        ret = __nvs_block_erase(block_idx);
        if(ret != OPRT_OK){
            return ret;
        }
    }else{
        if(block_head.block_state == NVS_BLOCK_STATE_UNINIT){
            ret = __nvs_block_erase(block_idx);
            if(ret != OPRT_OK){
                return ret;
            }
        }else{
            __nvs_block_initialize(block_idx, block_head);
            if(ret != OPRT_OK){
                return ret;
            }
        }
    }
    return OPRT_OK;
}




//校验地址是否合法
STATIC int __nvs_addr_verify(unsigned int start_addr, unsigned int end_addr)
{   
    int ret = OPRT_COM_ERROR;
    
    if(start_addr >= end_addr){
        return ret;
    }

    if((end_addr - start_addr)%NVS_BLOCK_SIZE != 0){
        return ret;
    }
    tuya_nvs_info.start_addr = start_addr;
    tuya_nvs_info.end_addr = end_addr;
    tuya_nvs_info.block_num = (end_addr - start_addr)/NVS_BLOCK_SIZE;
    return OPRT_OK;
}



//初始化存储区
int tuya_nvs_init(void)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    int i = 0;
    unsigned int start_addr = 0;
    unsigned int end_addr = 0;

    if(tuya_nvs_info.init_flag == TRUE){
        tkl_log_output("tuya_nvs already init\r\n");
        return OPRT_OK;
    }

    //引入存储区地址
    extern OPERATE_RET tkl_flash_get_nvs_partition(UINT32_T *start, UINT32_T *end);
    ret = tkl_flash_get_nvs_partition(&start_addr, &end_addr);
    if(ret != OPRT_OK){
        return OPRT_COM_ERROR;
    }
    // start_addr = 0;
    // end_addr = 0x5000;

    //获取存储区地址
    //校验4K对齐
    ret = __nvs_addr_verify(start_addr, end_addr);
    if(ret != OPRT_OK){
        return OPRT_COM_ERROR;
    }

    tuya_nvs_info.block_info = (NVS_BLOCK_INFO_T *)tkl_system_malloc(SIZEOF(NVS_BLOCK_INFO_T) * tuya_nvs_info.block_num);
    if(tuya_nvs_info.block_info == NULL){
        return OPRT_MALLOC_FAILED;
    }
    memset(tuya_nvs_info.block_info, 0, SIZEOF(NVS_BLOCK_INFO_T) * tuya_nvs_info.block_num);

//Statistical block info test
nvs_block_use_test = (TEST_BLOCK_USE*)tkl_system_malloc(SIZEOF(TEST_BLOCK_USE) * tuya_nvs_info.block_num);
if(nvs_block_use_test == NULL){
    return OPRT_MALLOC_FAILED;
}else{
    for(i=0; i<tuya_nvs_info.block_num; i++){
        nvs_block_use_test[i].empty_cnt = 0;
        nvs_block_use_test[i].active_cnt = 0;
        nvs_block_use_test[i].full_cnt = 0;
        nvs_block_use_test[i].dirty_cnt = 0;
        nvs_block_use_test[i].bad_cnt = 0;
    }
}

    for(i=0; i<tuya_nvs_info.block_num; i++){
        ret = __nvs_block_head_load(i);
        if(ret != OPRT_OK){
            tkl_log_output("blk:%d head load err\r\n",i);
            return OPRT_COM_ERROR;
        }
    }

    ret = __nvs_block_load();
    if(ret != OPRT_OK){
        tkl_log_output("item load err\r\n");
        return OPRT_COM_ERROR;
    }

    ret = tkl_mutex_create_init(&tuya_nvs_mutex);
    if(ret != OPRT_OK){
        tkl_log_output("tuya_nvs_mutex err\r\n");
        return OPRT_COM_ERROR;
    }

    tuya_nvs_start_defrag_time = tkl_system_get_millisecond();
    tuya_nvs_info.init_flag = TRUE;
    return OPRT_OK;
}


//单个 block 查找key
STATIC OPERATE_RET __nvs_find_key_in_block(UCHAR_T block_idx, CHAR_T *key, UCHAR_T key_len, UCHAR_T *item_idx, BOOL_T *flag)
{
    int i = 0;
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T item_status;
    UCHAR_T item_count = 0;
    UCHAR_T key_checksum = 0;
    NVS_ITEM_T item;
    
    key_checksum = __nvs_checksum((UCHAR_T *)key, key_len);

    for(i=0; i<tuya_nvs_info.block_info[block_idx].next_empty_pos; i=i+item_count){
        ret = __nvs_bitmap_status_get(block_idx, i, &item_status);
        if(ret != OPRT_OK){
            tkl_log_output("nvs get bitmap status err\r\n");
            return ret;
        }
        //skip discard item
        if(item_status == NVS_ITEM_STATE_DISCARD){
            item_count = 1;
            continue;
        }else if(item_status == NVS_ITEM_STATE_WRITTEN){
            ret = __nvs_read_one_item(block_idx, i, &item);
            if(ret != OPRT_OK){
                return ret;
            }
            //tkl_log_output("key old_check=%d,new_check=%d\r\n",item.item_head.key_checksum,key_checksum);
            //tkl_log_output("key old_len=%d,new_len=%d\r\n",strlen(item.item_head.key), key_len);
            if(key_checksum == item.item_head.key_checksum){
                if(memcmp(key, item.item_head.key, key_len) == 0){
                    *item_idx = i;
                    *flag = TRUE;
                    break;
                }
            }
            item_count = item.item_head.count;
        }
    }
    return OPRT_OK;
}




//KV区查找key,给出定位
STATIC OPERATE_RET __nvs_find_key(CHAR_T *key, UCHAR_T key_len, UCHAR_T block_type)
{
    OPERATE_RET ret = OPRT_OK;
    int i= 0;
    BOOL_T is_find = FALSE;
    UCHAR_T item_idx = 0xFF;

    __nvs_kv_position_reset();
    if((block_type&0xFF) != NVS_BLOCK_TYPE_READ_ONLY){
        for(i=1; i<tuya_nvs_info.block_num; i++){
            if(tuya_nvs_info.block_info[i].state == NVS_BLOCK_STATE_ACTIVE || \
            tuya_nvs_info.block_info[i].state == NVS_BLOCK_STATE_FULL){
                ret = __nvs_find_key_in_block(i, key, key_len, &item_idx, &is_find);
                if(ret != OPRT_OK){
                    return OPRT_COM_ERROR;
                }else{
                    if(is_find == TRUE){
                        tuya_nvs_old_kv_pos.find_flag = is_find;
                        tuya_nvs_old_kv_pos.block_idx = i;
                        tuya_nvs_old_kv_pos.item_idx = item_idx;
                        //tkl_log_output("old kv is is_find=TRUE,blk=%d,item=%d\r\n",i,item_idx);
                        break;
                    }
                }
            }
        }
    }else{
        ret = __nvs_find_key_in_block(0, key, key_len, &item_idx, &is_find);
        if(ret != OPRT_OK){
            return OPRT_COM_ERROR;
        }else{
            if(is_find == TRUE){
                tuya_nvs_old_kv_pos.find_flag = is_find;
                tuya_nvs_old_kv_pos.block_idx = i;
                tuya_nvs_old_kv_pos.item_idx = item_idx;
                tkl_log_output("old kv is is_find=TRUE,blk=%d,item=%d\r\n",i,item_idx);
            }
        }
    }
    return OPRT_OK;
}


//比对新旧数据是否相同
STATIC OPERATE_RET __nvs_value_compare(UCHAR_T *value, USHORT_T value_len, BOOL_T *is_same)
{
    OPERATE_RET ret = OPRT_OK;
    NVS_ITEM_T item;
    UCHAR_T *new = value;
    USHORT_T left_len = (USHORT_T)value_len;
    USHORT_T cmp_len = 0;
    UCHAR_T cmp_start_idx = 0;
    UCHAR_T cmp_count = 0;
    int i = 0;

    if(tuya_nvs_old_kv_pos.block_idx >= tuya_nvs_info.block_num || tuya_nvs_old_kv_pos.item_idx >= NVS_ITEM_TOTAL){
        return OPRT_COM_ERROR;
    }
    if(tuya_nvs_info.block_info[tuya_nvs_old_kv_pos.block_idx].state == NVS_BLOCK_STATE_UNINIT){
        return OPRT_COM_ERROR;
    }

    ret = __nvs_read_one_item(tuya_nvs_old_kv_pos.block_idx, tuya_nvs_old_kv_pos.item_idx, &item);
    if(ret != OPRT_OK){
        return OPRT_COM_ERROR;
    }
    //每次读取item head 必须checksum,保证item信息的可靠性
    if(item.item_head.checksum != __nvs_checksum(item.data, 21)){
        return OPRT_COM_ERROR;
    }
    tuya_nvs_old_kv_pos.item_count = item.item_head.count;//记录旧数据的item数量

    //先简单判断长度一致性
    if(item.item_head.datasize != left_len){
        *is_same = FALSE;
        //tkl_log_output("value len is unequal\r\n");
        return OPRT_OK;
    }

    //先简单比对data_checksum
    if(item.item_head.data_checksum != __nvs_checksum(value, value_len)){
        *is_same = FALSE;
        return OPRT_OK;
    }

    //短数据比较开始
    if(left_len <= 8){
        if(memcmp(&item.data[24], value, left_len) == 0){
            *is_same = TRUE;
        }else{
            *is_same = FALSE;
        }
        return OPRT_OK;
    }

    //长数据比较开始
    //step1:比较前8个字节
    if(memcmp(&item.data[24], new, 8) != 0){ 
        *is_same = FALSE;
        return OPRT_OK;
    }
    new += 8;
    left_len -= 8;
    cmp_start_idx = tuya_nvs_old_kv_pos.item_idx+1;
    cmp_count = item.item_head.count;
    //tkl_log_output("cmp old_item start=%d,cmp_count=%d\r\n",tuya_nvs_old_kv_pos.item_idx, cmp_count);
    //step2:比较第2个cmp_count开始的剩余的字节，每32字节比一次
    for(i=cmp_start_idx; i<tuya_nvs_old_kv_pos.item_idx+cmp_count; i++){
        cmp_len = left_len<NVS_ITEM_SIZE ? left_len:NVS_ITEM_SIZE;
        memset(&item, 0xFF, NVS_ITEM_SIZE);
        ret = __nvs_read_one_item(tuya_nvs_old_kv_pos.block_idx, i, &item);
        if(ret != OPRT_OK){
            tkl_log_output("2 read item data\r\n");
            return OPRT_COM_ERROR;
        }
        if(memcmp(new, &item, cmp_len) != 0){
            *is_same = FALSE;
            return OPRT_OK;
        }
        left_len -= cmp_len;
        new += cmp_len;
    }
    *is_same = TRUE;
    return OPRT_OK;
}





//写入数据到flash中
STATIC OPERATE_RET __nvs_write_value(UCHAR_T block_idx, CHAR_T *key, UCHAR_T key_len, UCHAR_T *value, USHORT_T len)
{
    OPERATE_RET ret = OPRT_OK;
    int i = 0;
    UCHAR_T new_item_count = 0;
    UCHAR_T write_start_idx = 0;
    UCHAR_T write_bitmap_idx = 0;
    UCHAR_T write_bitmap_count = 0;
    USHORT_T left_len = 0, copy_len = 0;
    UCHAR_T *data = value;
    NVS_ITEM_T item;

    //1.计算数据量
    if(len <= 8){
        new_item_count = 1;
    }else{
        new_item_count = (len-8)/32 + 2;
    }

    //2.判断剩余item是否够用
    if(new_item_count > (NVS_ITEM_TOTAL - tuya_nvs_info.block_info[block_idx].next_empty_pos)){
        //标记满块
        ret = __nvs_update_block_status(block_idx, NVS_BLOCK_STATE_FULL);
        if(ret == OPRT_OK){
            return OPRT_EXCEED_UPPER_LIMIT;
        }else{
            return OPRT_COM_ERROR;
        }
    }

    //3.写入数据到item中
    memset(&item, 0xFF, NVS_ITEM_SIZE);
    item.item_head.count = new_item_count;
    item.item_head.datasize = len;
    item.item_head.data_checksum = __nvs_checksum(value, len);
    memcpy(item.item_head.key, key, key_len);
    item.item_head.key[key_len] = 0;
    item.item_head.key_checksum = __nvs_checksum((UCHAR_T *)key, key_len);
    item.item_head.checksum     = __nvs_checksum(item.data, 21);
    //item.item_head.reserve[0] = 0xFF;
    //item.item_head.reserve[1] = 0xFF;
    memcpy(item.item_head.data, value, len<=8 ? len:8);
    write_start_idx = tuya_nvs_info.block_info[block_idx].next_empty_pos;
    write_bitmap_idx = tuya_nvs_info.block_info[block_idx].next_empty_pos;
    write_bitmap_count = new_item_count;
    tkl_log_output("write_count=%d\r\n",new_item_count);
// for(i=0;i<32;i++){
//     if(i%16 == 0){
//         tkl_log_output("\r\n");
//     }
//     tkl_log_output("%02x ",item.data[i]);
// }
// tkl_log_output("\r\n");

    ret = __nvs_write_one_item(block_idx, write_start_idx, item);
    if(ret != OPRT_OK){
        tkl_log_output("write head err ret=%d\r\n",ret);
        return OPRT_COM_ERROR;
    }

    if(new_item_count > 1){
        copy_len = NVS_ITEM_SIZE;
        left_len = len - 8;
        data += 8;
        write_start_idx++;
        new_item_count--;
        for(i=write_start_idx; i<(write_start_idx+new_item_count);i++){
            copy_len = left_len<NVS_ITEM_SIZE ? left_len:NVS_ITEM_SIZE;
            memset(&item, 0xFF,NVS_ITEM_SIZE);
            memcpy(&item, data, copy_len);
// tkl_log_output("copy_len=%d,left_len=%d\r\n",copy_len,left_len);
// for(k=0;k<copy_len;k++){
//     if(k%16 == 0){
//         tkl_log_output("\r\n");
//     }
//     tkl_log_output("%02x ",data[k]);
// }
// tkl_log_output("\r\n");
            ret = __nvs_write_one_item(block_idx, i, item);
            if(ret != OPRT_OK){
                return OPRT_COM_ERROR;
            }
            left_len -= copy_len;
            data += copy_len;
        }
    }
   
    //4.修改空item的bitmap表   empty->writen
    ret = __nvs_bitmap_multi_modify(block_idx, write_bitmap_idx, NVS_ITEM_STATE_WRITTEN, write_bitmap_count);
    if(ret != OPRT_OK){
        return ret;
    }

    //5.修改旧数据对应的bitmap表,如果有旧数据的话 written->discard
    if(tuya_nvs_old_kv_pos.find_flag == TRUE){
        if((tuya_nvs_old_kv_pos.block_idx < tuya_nvs_info.block_num) && (tuya_nvs_old_kv_pos.item_idx < NVS_ITEM_TOTAL) && (tuya_nvs_old_kv_pos.item_count <= NVS_ITEM_TOTAL)){
            ret = __nvs_bitmap_multi_modify(tuya_nvs_old_kv_pos.block_idx, tuya_nvs_old_kv_pos.item_idx, NVS_ITEM_STATE_DISCARD, tuya_nvs_old_kv_pos.item_count);
            if(ret != OPRT_OK){
                __nvs_kv_position_reset();
                return ret;
            }
        }
    }

    //6.确认旧数据所在block是否清空
    if(tuya_nvs_info.block_info[tuya_nvs_old_kv_pos.block_idx].written_item_num == 0){
        __nvs_update_block_status(tuya_nvs_old_kv_pos.block_idx, NVS_BLOCK_STATE_DIRTY);
        tuya_nvs_info.block_info[tuya_nvs_old_kv_pos.block_idx].move_num = 0;
    }

    __nvs_kv_position_reset();
    return OPRT_OK;

}



//all_defrag:全部整理标志
STATIC OPERATE_RET __nvs_find_defrag(UCHAR_T *all_defrag, UCHAR_T *block_idx)
{
    int i = 0;
    UCHAR_T find_block_idx = 0xFF;
    UCHAR_T empty_block_num = 0;

    if(!all_defrag || !block_idx){
        return OPRT_COM_ERROR;
    }

    for(i=1; i<tuya_nvs_info.block_num; i++){
        if(tuya_nvs_info.block_info[i].state == NVS_BLOCK_STATE_FULL){
            if(tuya_nvs_info.block_info[i].written_item_num <= NVS_DEFRAG_WRITTEN_NUM){
                *block_idx = i;
                *all_defrag = FALSE;
                tkl_log_output("blk:%x need defrag\r\n",i);
                return OPRT_OK;
            }else{
                //tkl_log_output("find_defrag idx=%x,written_item_num=%d\r\n", i,tuya_nvs_info.block_info[i].written_item_num);
                tkl_log_output("no need defrag\r\n");
        }
        }
    }

    //计算剩余空块
    for(i=1; i<tuya_nvs_info.block_num; i++){
        if(tuya_nvs_info.block_info[i].state == NVS_BLOCK_STATE_EMPTY){
            empty_block_num++;
        }
    }

    //有且仅剩一个空块，必须碎片整理，且全部整理
    if(empty_block_num <= 1){
        if(__nvs_find_block(NVS_BLOCK_STATE_FULL, &find_block_idx)){
            *block_idx = find_block_idx;
            *all_defrag = TRUE;
            return OPRT_OK; 
        }else{
            return OPRT_COM_ERROR;
        }
    }
    tkl_log_output("empty_block_num=%d > 1\r\n",empty_block_num);
    *block_idx = 0xFF;
    return OPRT_OK;
}




//KV碎片整理，开机30s后开启碎片整理,只读区不参与
STATIC OPERATE_RET __nvs_defrag(VOID)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T src_block_idx = 0xFF;
    UCHAR_T dst_block_idx = 0xFF;
    UCHAR_T block_idx = 0xFF;
    UCHAR_T move_count = 0;
    BOOL_T need_erase = FALSE;
    int i = 0;

    //碎片整理使能
    if(tuya_nvs_defrag_enable == FALSE){
        tkl_log_output("defrag no enable\r\n");
        return OPRT_OK;
    }
    tkl_log_output("defrag process\r\n");
    //优先处理 dirty/bad block
    if(__nvs_find_block(NVS_BLOCK_STATE_DIRTY, &block_idx)){
        need_erase = TRUE;
    }else if(__nvs_find_block(NVS_BLOCK_STATE_BAD, &block_idx)){
        need_erase = TRUE;
    }

    if(need_erase == TRUE){
        tkl_log_output("need_erase=%d\r\n", need_erase);
        ret = __nvs_block_erase(block_idx);
        if(ret != OPRT_OK){
            tkl_log_output("erase dirty/bad err\r\n");
        }
        return ret;
    }
    tkl_log_output("MOVE process\r\n");
    //通用搬移流程
    UCHAR_T item_status = 0;
    UCHAR_T item_start = 0;
    UCHAR_T item_idx = 0;
    UCHAR_T item_count = 0;
    UCHAR_T written_num = 0;
    UCHAR_T all_defrag = FALSE;
    NVS_ITEM_T item;
    //查找上次未搬移完的block
    for(i=0; i<tuya_nvs_info.block_num; i++){
        if(tuya_nvs_info.block_info[i].move_num != 0){
            src_block_idx = i;
            written_num = tuya_nvs_info.block_info[i].written_item_num;
        }
    }
//tkl_log_output("last_blk=%x,written=%d\r\n",src_block_idx,written_num);
    //未找到已经搬移一部分的full block,直接找新的full block
    if(src_block_idx == 0xFF){
        if(__nvs_find_defrag(&all_defrag, &block_idx) == OPRT_OK){
            src_block_idx = block_idx;
            written_num = tuya_nvs_info.block_info[block_idx].written_item_num;
            __nvs_full_block_set(block_idx);//记录当前的full block idx
        }
    }

    if(src_block_idx != 0xFF && written_num <= NVS_ITEM_TOTAL){
        //第一次搬移需要计算搬移数量
        if(tuya_nvs_info.block_info[src_block_idx].move_num == 0){
            if(all_defrag){
                tuya_nvs_info.block_info[src_block_idx].move_num = written_num;
            }else{
                tuya_nvs_info.block_info[src_block_idx].move_num = NVS_DEFRAG_WRITTEN_NUM/4 ;
            }
            //tkl_log_output("first move blk=%d\r\n",src_block_idx);
        }
//tkl_log_output("written_num=%d,move_num=%d\r\n",written_num,tuya_nvs_info.block_info[src_block_idx].move_num);
        move_count = tuya_nvs_info.block_info[src_block_idx].written_item_num>tuya_nvs_info.block_info[src_block_idx].move_num? tuya_nvs_info.block_info[src_block_idx].move_num:tuya_nvs_info.block_info[src_block_idx].written_item_num;
tkl_log_output("move_count=%d\r\n",move_count);
        for(item_idx=0; item_idx<NVS_ITEM_TOTAL; item_idx=item_idx+item_count){
            item_count = 1;
            if(move_count == 0){
                tkl_log_output("move_count===0\r\n");
                break;
            }
            ret = __nvs_bitmap_status_get(src_block_idx, item_idx, &item_status);
            if(ret != OPRT_OK){
                tkl_log_output("nvs get bitmap status err\r\n");
            }
            //skip discard/empty item
            if(item_status != NVS_ITEM_STATE_WRITTEN){
                continue;
            }

            ret = __nvs_read_one_item(src_block_idx, item_idx, &item);
            if(ret != OPRT_OK){
                tkl_log_output("item load err blk:%d\r\n", src_block_idx);
                return OPRT_COM_ERROR;
            }

            //chceksum ERR
            if(item.item_head.checksum != __nvs_checksum(item.data, 21)){
                //校验 KV头 checksum 失败
                continue;
            }
//tkl_log_output("item_count=%d\r\n",item.item_head.count);
            //只有存在 ACTIVE block 才进行搬移
            if(__nvs_find_block(NVS_BLOCK_STATE_ACTIVE, &dst_block_idx)){
                if(item.item_head.count > (NVS_ITEM_TOTAL - tuya_nvs_info.block_info[dst_block_idx].next_empty_pos)){
                    ret = __nvs_update_block_status(dst_block_idx, NVS_BLOCK_STATE_FULL);
                    //剩余空间不够搬移,切换到空的block
                    if(__nvs_find_block(NVS_BLOCK_STATE_EMPTY, &dst_block_idx)){
                        ret = __nvs_update_block_status(dst_block_idx, NVS_BLOCK_STATE_ACTIVE);
                        if(ret != OPRT_OK){ 
                            return OPRT_COM_ERROR;
                        }
                    }else{
                        tkl_log_output("blk not enough\r\n");
                        //此处应有特殊处理，否则没有block可以使用了
                        return OPRT_COM_ERROR;
                    }
                }
                __nvs_active_block_set(dst_block_idx);

                item_start = tuya_nvs_info.block_info[dst_block_idx].next_empty_pos;
                item_count = item.item_head.count;
                //搬移块中存在将要写入的旧数据
                if((tuya_nvs_old_kv_pos.find_flag==TRUE) && (tuya_nvs_old_kv_pos.block_idx == src_block_idx)){
                    if(tuya_nvs_old_kv_pos.item_idx == item_idx){
                        tkl_log_output("old KV in defrag src blk=%d\r\n",src_block_idx);
                        continue;
                    }
                }

                //1.搬移数据内容
                for(i=0; i<item_count; i++){
                    memset(&item, 0xFF, NVS_ITEM_SIZE);
                    ret = __nvs_read_one_item(src_block_idx, item_idx+i, &item);
                    if(ret != OPRT_OK){
                        return OPRT_COM_ERROR;
                    }
                    ret = __nvs_write_one_item(dst_block_idx, item_start+i, item);
                    if(ret != OPRT_OK){
                        return OPRT_COM_ERROR;
                    }
                    //move_count = move_count==0? 0:move_count--;
                    if(move_count > 0){
                        move_count--;
                    }
                }
                //2.修改新位置的bitmap
                ret = __nvs_bitmap_multi_modify(dst_block_idx, item_start, NVS_ITEM_STATE_WRITTEN, item_count);
                if(ret != OPRT_OK){
                    return OPRT_COM_ERROR;
                }

                //2.修改旧位置的bitmap
                ret = __nvs_bitmap_multi_modify(src_block_idx, item_idx, NVS_ITEM_STATE_DISCARD, item_count);
                if(ret != OPRT_OK){
                    return OPRT_COM_ERROR;
                }
                //tkl_log_output("move_count left=%d\r\n",move_count);
            }else{
                return OPRT_OK;
            }
        }
        if(tuya_nvs_info.block_info[src_block_idx].written_item_num == 0){
            __nvs_update_block_status(src_block_idx, NVS_BLOCK_STATE_DIRTY);
            tuya_nvs_info.block_info[src_block_idx].move_num = 0;
        }
    }
    return OPRT_OK;
}


//写入数据流程
STATIC OPERATE_RET __nvs_write_process(CHAR_T *key, UCHAR_T key_len, UCHAR_T *value, USHORT_T len)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T block_idx = 0xFF;
    BOOL_T active_is_find = FALSE;
    BOOL_T active_is_full = FALSE;

    tkl_log_output("write process\r\n");
    //2:找到active块区
    active_is_find = __nvs_find_block(NVS_BLOCK_STATE_ACTIVE, &block_idx);

    if(active_is_find == TRUE){
        ret = __nvs_write_value(block_idx, key, key_len, value, len);
        if(ret == OPRT_EXCEED_UPPER_LIMIT){
            //active 满 更新为full状态
            active_is_full = TRUE;
        }else if(ret != OPRT_OK){
            return ret;
        }
    }
    
    if(active_is_find == FALSE || active_is_full == TRUE){
        //寻找新的空块
//tkl_log_output("active_is_find=%d,active_is_full=%d\r\n",active_is_find,active_is_full);
        if(__nvs_find_block(NVS_BLOCK_STATE_EMPTY, &block_idx) == FALSE){
            //找不到空块
            if((__nvs_find_block(NVS_BLOCK_STATE_DIRTY, &block_idx) == TRUE) || (__nvs_find_block(NVS_BLOCK_STATE_BAD, &block_idx) == TRUE)){
                //存在脏块或坏块,执行擦除
                ret = __nvs_block_erase(block_idx);
                if(ret != OPRT_OK){
                    return OPRT_COM_ERROR;
                }
            }
            tkl_log_output("blk not enough\r\n");
            return OPRT_EXCEED_UPPER_LIMIT;
        }else{
            //更新空块为active状态
            ret = __nvs_update_block_status(block_idx, NVS_BLOCK_STATE_ACTIVE);
            if(ret == OPRT_OK){
                __nvs_active_block_set(block_idx);
                ret = __nvs_write_value(block_idx, key, key_len, value, len);
                if(ret != OPRT_OK){
                    return OPRT_COM_ERROR;
                }
            }else{
                return OPRT_COM_ERROR;
            }

        }
    }
    return OPRT_OK;
}


//读取KV数据内容
STATIC OPERATE_RET __nvs_read_value(UCHAR_T *value, USHORT_T *len)
{
    OPERATE_RET ret = OPRT_OK;
    NVS_ITEM_T item;
    UCHAR_T data_checksum = 0;
    USHORT_T data_size = 0;
    UCHAR_T copy_len = 0;
    UCHAR_T left_len = 0;
    UCHAR_T count = 0;
    UCHAR_T *data = value; 
    int i = 0;
    if((tuya_nvs_old_kv_pos.block_idx >= tuya_nvs_info.block_num) && (tuya_nvs_old_kv_pos.item_idx >= NVS_ITEM_TOTAL)){
        return OPRT_INVALID_PARM;
    }

    //1.读取头信息
    ret = __nvs_read_one_item(tuya_nvs_old_kv_pos.block_idx, tuya_nvs_old_kv_pos.item_idx, &item);
    if(ret != OPRT_OK){
        return OPRT_COM_ERROR;
    }

// tkl_log_output("read head:\r\n");
// for(k=0;k<32;k++){
//     if(k%16 == 0){
//         tkl_log_output("\r\n");
//     }
//     tkl_log_output("%02x ",item.data[k]);
// }
// tkl_log_output("\r\n");
// tkl_log_output("len=%d,item.item_head.datasize=%d\r\n",len,item.item_head.datasize);
    if(item.item_head.checksum != __nvs_checksum(item.data, 21)){
        tkl_log_output("read head check err\r\n");
        return OPRT_COM_ERROR;
    }

    if(*len < item.item_head.datasize){
        *len = item.item_head.datasize;
        tkl_log_output("value len err\r\n");
        return OPRT_COM_ERROR;
    }
    *len = item.item_head.datasize;
    //2.读取数据
    data_checksum = item.item_head.data_checksum;
    data_size = item.item_head.datasize;
    count = item.item_head.count;
    copy_len = item.item_head.datasize<8 ? item.item_head.datasize:8;
tkl_log_output("data_size=%d\r\n",data_size);
    if(count == 1){
        memcpy(value, item.item_head.data, copy_len);
        return OPRT_OK;
    }else if (count > 1){
        memcpy(data, item.item_head.data, copy_len);//拷贝前8个字节
        left_len = item.item_head.datasize - copy_len;
        data += copy_len;
        for(i=0; i<(count-1);i++){
            copy_len = left_len<NVS_ITEM_SIZE ? left_len:NVS_ITEM_SIZE;
            memset(&item, 0,NVS_ITEM_SIZE);
            ret = __nvs_read_one_item(tuya_nvs_old_kv_pos.block_idx, (tuya_nvs_old_kv_pos.item_idx+1)+i, &item);
            if(ret != OPRT_OK){
                return OPRT_COM_ERROR;
            }
            memcpy(data, &item, copy_len);
            left_len -= copy_len;
            data += copy_len;
        }
    }else{
        return OPRT_COM_ERROR;
    }

    //3.读取数据校验
    if(data_checksum == __nvs_checksum(value, data_size)){
        return OPRT_OK;
    }else{
        tkl_log_output("chaek1=%x,check2=%x\r\n",data_checksum,__nvs_checksum(value, data_size));
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}


//KV写入接口
OPERATE_RET tuya_nvs_write(CHAR_T *key, UCHAR_T *value, USHORT_T len)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T key_len = 0;

    if(tuya_nvs_info.init_flag == FALSE){
        return OPRT_NOT_SUPPORTED;
    }

    if (!key || !value) {
        return OPRT_INVALID_PARM;
    }

    key_len = strlen(key);
    if(key_len > 15){
        tkl_log_output("key is too long,len=%d,key=%s\r\n",key_len,key);
        return OPRT_INVALID_PARM;
    }

    if(tuya_nvs_defrag_enable == FALSE){
        if((tkl_system_get_millisecond() - tuya_nvs_start_defrag_time) >= NVS_DEFRAG_START_TIME){
            tkl_log_output("defrag enable%d,%d\r\n",tkl_system_get_millisecond(), tuya_nvs_start_defrag_time);
            tuya_nvs_defrag_enable = TRUE;
        }
    }

    tkl_mutex_lock(tuya_nvs_mutex);
    //step1:查找是否存在旧数据
    BOOL_T value_is_same = TRUE;
    ret = __nvs_find_key(key, key_len, NVS_BLOCK_TYPE_READ_WRITE);
    if(ret == OPRT_OK){
        if(tuya_nvs_old_kv_pos.find_flag == TRUE){
            tkl_log_output("find old KV %s\r\n",key);
            ret = __nvs_value_compare(value, len, &value_is_same);
            if(ret == OPRT_OK){
                //数据内容一致,不需要存储
                if(value_is_same){
                    __nvs_kv_position_reset();
                    tkl_log_output("This KV-value is same\r\n");
                    tkl_mutex_unlock(tuya_nvs_mutex);
                    return ret;
                }else{
                    //tkl_log_output("This KV-value is change\r\n");
                }
            }else{
                tkl_log_output("write KV-value cmp err ret=%d\r\n",ret);
            }
        }else{
            tkl_log_output("write no find old KV %s\r\n",key);
        }
    }else{
        tkl_mutex_unlock(tuya_nvs_mutex);
        return ret;
    }

    //step2:碎片整理
    ret = __nvs_defrag();
    if(ret != OPRT_OK){
        __nvs_kv_position_reset();
        tkl_log_output("__nvs_defrag err\r\n");
        tkl_mutex_unlock(tuya_nvs_mutex);
        return OPRT_COM_ERROR;
    }

    //step3:写入数据
    ret = __nvs_write_process(key, key_len, value, len);
    if(ret != OPRT_OK){
        __nvs_kv_position_reset();
        tkl_mutex_unlock(tuya_nvs_mutex);
        return OPRT_COM_ERROR;
    }

    __nvs_kv_position_reset();
    tkl_mutex_unlock(tuya_nvs_mutex);
    return OPRT_OK;
}


//KV读取接口
int tuya_nvs_read(CHAR_T *key, UCHAR_T *value, USHORT_T len)
{   
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T key_len = 0;
    USHORT_T read_len = len;
    if(tuya_nvs_info.init_flag == FALSE){
        return OPRT_NOT_SUPPORTED;
    }

    if (!key || !value || len == 0) {
        return OPRT_INVALID_PARM;
    }

    key_len = strlen(key);
    if(key_len > 15){
        tkl_log_output("key is too long\r\n");
        return OPRT_INVALID_PARM;
    }
    tkl_mutex_lock(tuya_nvs_mutex);
    //1.查找key是否存在
    ret = __nvs_find_key(key, key_len, NVS_BLOCK_TYPE_READ_WRITE);
    if(ret == OPRT_OK){
        if(tuya_nvs_old_kv_pos.find_flag == TRUE){
            //找到KV
            ret = __nvs_read_value(value, &read_len);
            __nvs_kv_position_reset();
            tkl_log_output("read value ret=%d\r\n",ret);
            tkl_mutex_unlock(tuya_nvs_mutex);
            return read_len;
        }else{
            tkl_log_output("Key does not exist\r\n");
            tkl_mutex_unlock(tuya_nvs_mutex);
            return OPRT_NOT_EXIST;
        }
    }else{
        tkl_log_output("read find key err\r\n");
        tkl_mutex_unlock(tuya_nvs_mutex);
        return OPRT_COM_ERROR;
    }
    tkl_mutex_unlock(tuya_nvs_mutex);
    
    return read_len;
}


//KV擦除接口
OPERATE_RET tuya_nvs_erase(CHAR_T *key)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T key_len = 0;
    NVS_ITEM_T item;
    if(tuya_nvs_info.init_flag == FALSE){
        return OPRT_NOT_SUPPORTED;
    }

    if (!key) {
        return OPRT_INVALID_PARM;
    }

    key_len = strlen(key);
    if(key_len > 15){
        tkl_log_output("key is too long\r\n");
        return OPRT_INVALID_PARM;
    }
    tkl_mutex_lock(tuya_nvs_mutex);
    //1.查找key是否存在
    ret = __nvs_find_key(key, key_len, NVS_BLOCK_TYPE_READ_WRITE);
    if(ret == OPRT_OK){
        if(tuya_nvs_old_kv_pos.find_flag == TRUE){
            //找到位置,擦除KV
            memset(&item, 0xFF, NVS_ITEM_SIZE);
            ret = __nvs_read_one_item(tuya_nvs_old_kv_pos.block_idx, tuya_nvs_old_kv_pos.item_idx, &item);
            if(ret != OPRT_OK){
                __nvs_kv_position_reset();
                tkl_mutex_unlock(tuya_nvs_mutex);
                return OPRT_COM_ERROR;
            }
            //校验item head checksum,保证item head信息的可靠性
            if(item.item_head.checksum != __nvs_checksum(item.data, 21)){
                __nvs_kv_position_reset();
                tkl_mutex_unlock(tuya_nvs_mutex);
                return OPRT_COM_ERROR;
            }
            tuya_nvs_old_kv_pos.item_count = item.item_head.count;//记录旧数据的item数量
// 调试修改bitmap未完成时断电 //
// int m = 0;    
// for(m=0; m<tuya_nvs_old_kv_pos.item_count; m++){
//     ret = __nvs_bitmap_and_info_modify(tuya_nvs_old_kv_pos.block_idx, tuya_nvs_old_kv_pos.item_idx+m, NVS_ITEM_STATE_DISCARD);
//     if(ret != OPRT_OK){
//         //break;
//     }
//     tkl_system_reset();
// }
            ret = __nvs_bitmap_multi_modify(tuya_nvs_old_kv_pos.block_idx, tuya_nvs_old_kv_pos.item_idx, NVS_ITEM_STATE_DISCARD, tuya_nvs_old_kv_pos.item_count);
            __nvs_kv_position_reset();
            tkl_mutex_unlock(tuya_nvs_mutex);
            return ret;
        }else{
            tkl_log_output("key is not find\r\n");
            tkl_mutex_unlock(tuya_nvs_mutex);
            return OPRT_NOT_EXIST;
        }
    }else{
        tkl_mutex_unlock(tuya_nvs_mutex);
        return OPRT_COM_ERROR;
    }

    __nvs_kv_position_reset();
    tkl_mutex_unlock(tuya_nvs_mutex);
    return OPRT_OK;
}

//只读区-写入接口
OPERATE_RET tuya_nvs_write_once(CHAR_T *key, UCHAR_T *value, USHORT_T len)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T key_len = 0;
    if(tuya_nvs_info.init_flag == FALSE){
        return OPRT_NOT_SUPPORTED;
    }

    if (!key || !value) {
        return OPRT_INVALID_PARM;
    }

    key_len = strlen(key);
    if(key_len > 15){
        tkl_log_output("key is too long\r\n");
        return OPRT_INVALID_PARM;
    }
    tkl_mutex_lock(tuya_nvs_mutex);
    ret = __nvs_find_key(key, key_len, NVS_BLOCK_TYPE_READ_ONLY);
    if(ret == OPRT_OK){
        if(tuya_nvs_old_kv_pos.find_flag == TRUE){
            __nvs_kv_position_reset();
            tkl_log_output("key is exist\r\n");
            tkl_mutex_unlock(tuya_nvs_mutex);
            return OPRT_COM_ERROR;
        }
    }else{
        tkl_mutex_unlock(tuya_nvs_mutex);
        return OPRT_COM_ERROR;
    }

    //未找到KV,第一次写入
    ret = __nvs_write_value(0, key, key_len, value, len);
    if(ret != OPRT_OK){
        tkl_log_output("nvs write err\r\n");
    }
    tkl_mutex_unlock(tuya_nvs_mutex);
    return ret;
}


//只读区-读取接口
OPERATE_RET tuya_nvs_read_once(CHAR_T *key, UCHAR_T *value, USHORT_T *len)
{
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T key_len = 0;
    if(tuya_nvs_info.init_flag == FALSE){
        return OPRT_NOT_SUPPORTED;
    }

    if (!key || !value) {
        return OPRT_INVALID_PARM;
    }

    key_len = strlen(key);
    if(key_len > 15){
        tkl_log_output("key is too long\r\n");
        return OPRT_INVALID_PARM;
    }
    tkl_mutex_lock(tuya_nvs_mutex);
    //1.查找key是否存在
    ret = __nvs_find_key(key, key_len, NVS_BLOCK_TYPE_READ_ONLY);
    if(ret == OPRT_OK){
        if(tuya_nvs_old_kv_pos.find_flag == TRUE){
            //找到KV
            ret = __nvs_read_value(value, len);
            __nvs_kv_position_reset();
            tkl_log_output("read value ret=%d\r\n",ret);
            tkl_mutex_unlock(tuya_nvs_mutex);
            return ret;
        }else{
            tkl_log_output("Key does not exist\r\n");
            tkl_mutex_unlock(tuya_nvs_mutex);
            return OPRT_COM_ERROR;
        }
    }else{
        tkl_log_output("read find key err\r\n");
        tkl_mutex_unlock(tuya_nvs_mutex);
        return OPRT_COM_ERROR;
    }
    tkl_mutex_unlock(tuya_nvs_mutex);
    return OPRT_OK;
}





//打印所有block的信息
VOID tuya_nvs_print_block_info(VOID)
{   
    int i;
    tkl_log_output("tuya_nvs_info.block_num=%d\r\n",tuya_nvs_info.block_num);
    for(i=0;i<tuya_nvs_info.block_num;i++){
        tkl_log_output("idx=%d\r\n",tuya_nvs_info.block_info[i].idx);
        tkl_log_output("state=%x\r\n",tuya_nvs_info.block_info[i].state);
        tkl_log_output("type=%x\r\n",tuya_nvs_info.block_info[i].type);
        tkl_log_output("discard num=%d\r\n",tuya_nvs_info.block_info[i].discard_item_num);
        tkl_log_output("written num=%d\r\n",tuya_nvs_info.block_info[i].written_item_num);
        tkl_log_output("next empty pos=%d\r\n",tuya_nvs_info.block_info[i].next_empty_pos);
        tkl_log_output("move num=%d\r\n",tuya_nvs_info.block_info[i].move_num );
        tkl_log_output("empty_cnt=%d\r\n",nvs_block_use_test[i].empty_cnt);
        tkl_log_output("active_cnt=%d\r\n",nvs_block_use_test[i].active_cnt);
        tkl_log_output("full_cnt=%d\r\n",nvs_block_use_test[i].full_cnt);
        tkl_log_output("dirty_cnt=%d\r\n",nvs_block_use_test[i].dirty_cnt);
        tkl_log_output("bad_cnt=%d\r\n",nvs_block_use_test[i].bad_cnt);
        tkl_log_output("/----------------------------------/\r\n");
    }
}


//打印单个block内容
VOID tuya_nvs_print_block_content(UCHAR_T block_idx)
{
    int i,j;
    OPERATE_RET ret = OPRT_OK;
    UCHAR_T *buf = tkl_system_malloc(4096);
    memset(buf,0,4096);
    ret = tkl_flash_read(tuya_nvs_info.start_addr+(block_idx*NVS_BLOCK_SIZE), buf, 4096);
    if(ret != OPRT_OK){
        tkl_log_output("read err\r\n");
    }
    for(j=0;j<16;j++){
        for(i=0;i<256;i++){
            if(i%16 == 0){
                tkl_log_output("\r\n");
            }
            tkl_log_output("%02x ",buf[j*256+i]);
        }
        tkl_log_output("\r\n\r\n");
    }
    tkl_system_free(buf);
}


//擦除所有用户block
VOID tuya_nvs_erase_all(VOID)
{
    int i = 1;
    for(i=1;i<tuya_nvs_info.block_num;i++){
        __nvs_block_erase(i);
    }
}

//碎片整理使能
VOID tuya_nvs_defrag_enable_test(void)
{
    tuya_nvs_defrag_enable = TRUE;
}





#!/bin/sh
APP_BIN_NAME=$1
APP_VERSION=$2
TARGET_PLATFORM=$3
APP_PATH=../../../$4
USER_CMD=$5

echo APP_BIN_NAME=$APP_BIN_NAME
echo APP_VERSION=$APP_VERSION
echo TARGET_PLATFORM=$TARGET_PLATFORM
echo APP_PATH=$APP_PATH
echo USER_CMD=$USER_CMD

export TUYA_APP_PATH=$APP_PATH
export TUYA_APP_NAME=$APP_BIN_NAME

USER_SW_VER=`echo $APP_VERSION | cut -d'-' -f1`

if type python3 >/dev/null 2>&1; then
	PYTHON=python3
elif type python2 >/dev/null 2>&1; then
	PYTHON=python2
else
	echo "Please run the following command to install the dependent libraries:"
	echo "sudo apt install -y python3"
	exit 1;
fi

APP_DIR_temp=$(echo $APP_PROJ_PATH)
if [ "x$APP_DIR_temp" != "x" ];then
    last_character=$(echo -n $APP_PROJ_PATH | tail -c 1)
    if [ "x$last_character" = 'x/' ];then
        APP_DIR_temp=${APP_PROJ_PATH%?}
    else
        APP_DIR_temp=$APP_PROJ_PATH
    fi
    APP_DIR=${APP_DIR_temp%/*}
else
APP_DIR=apps
fi

echo "Start Compile"
set -e

SYSTEM=`uname -s`
echo "system:"$SYSTEM
if [ $SYSTEM = "Linux" ]; then
	TOOL_DIR=package_tool/linux
	OTAFIX=${TOOL_DIR}/otafix
	ENCRYPT=${TOOL_DIR}/encrypt
	BEKEN_PACK=${TOOL_DIR}/beken_packager
	RT_OTA_PACK_TOOL=${TOOL_DIR}/rt_ota_packaging_tool_cli
	TY_PACKAGE=${TOOL_DIR}/package
else
	TOOL_DIR=package_tool/windows
	OTAFIX=${TOOL_DIR}/otafix.exe
	ENCRYPT=${TOOL_DIR}/encrypt.exe
	BEKEN_PACK=${TOOL_DIR}/beken_packager.exe
	RT_OTA_PACK_TOOL=${TOOL_DIR}/rt_ota_packaging_tool_cli.exe
	TY_PACKAGE=${TOOL_DIR}/package.exe
fi

APP_PATH=../../../$APP_DIR
# Applicant's obj directory
APP_OBJ_PATH=Debug/$APP_DIR

cd ../T1_os

#touch ../../../components/iot_component/src/tuya_main.c

echo "Removing TUYA APP Common and Components Objs"
# Remove TUYA APP OBJs first
if [ -e "${APP_OBJ_PATH}/$APP_BIN_NAME/src" ]; then
for i in `find ${APP_OBJ_PATH}/$APP_BIN_NAME/src -type d`; do
    echo "Deleting $i"
    rm -rf $i/*.o
done
fi

echo $(pwd)
# Remove TUYA Components OBJs first
if [ -e "Debug/application_components/" ]; then
for i in `find Debug/application_components -type d`; do
    echo "Deleting $i"
    rm -rf $i/*.o
done
fi

if [ -z $CI_PACKAGE_PATH ]; then
    echo "not is ci build"
else
	make APP_BIN_NAME=$APP_BIN_NAME USER_SW_VER=$USER_SW_VER APP_VERSION=$APP_VERSION clean -C ./
fi


if [ x$USER_CMD = "xclean" ];then
	make clean
	echo "*************************************************************************"
	echo "************************CLEAN SUCCESS************************************"
	echo "*************************************************************************"
	exit 0
fi

make APP_BIN_NAME=$APP_BIN_NAME USER_SW_VER=$USER_SW_VER APP_VERSION=$APP_VERSION $USER_CMD APP_DIR=$APP_DIR -j -C ./

echo "Start Combined"
cp ${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}*.bin tools/generate/
cp ${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}*.map tools/generate/

cd tools/generate/

./encrypt_fullbin ${APP_BIN_NAME}_${APP_VERSION}.bin 0 0 0 0

#crc_bin_size=$(stat --format=%s ${APP_BIN_NAME}_${APP_VERSION}_crc.bin)
#temp_a=$(expr $crc_bin_size / 8192)
#temp_b=$(expr $temp_a \* 8192)
#real_bin_size=$(expr $temp_b + 8192)
#echo $temp_a $temp_b $real_bin_size

#pad=$(expr $real_bin_size - $crc_bin_size)
#echo $crc_bin_size $pad
#dd if=/dev/zero bs=1 count=$pad | sed 's/\x00/\xff/g' > pad.bin
#dd if=/dev/zero bs=1 count=28 | sed 's/\x00/\xff/g' > pad2.bin
#cat ${APP_BIN_NAME}_${APP_VERSION}_crc.bin > ${APP_BIN_NAME}_${APP_VERSION}_ua.bin

echo "ua_file size:"
limit_size=1500000

echo $limit_size
bin_size=$(stat --format=%s ${APP_BIN_NAME}_${APP_VERSION}_crc.bin)
if [ $bin_size -gt $limit_size ];then
    echo "**********************${APP_BIN_NAME}_${APP_VERSION}_crc.bin***************"
	echo "************************** too large bin_size=${bin_size}**************************************"
	rm ${APP_BIN_NAME}_${APP_VERSION}_crc.bin #${APP_BIN_NAME}_${APP_VERSION}_ua.bin
	exit 1
fi
	
cat T1_bootloader.bin ${APP_BIN_NAME}_${APP_VERSION}_crc.bin  > ${APP_BIN_NAME}_QIO_${APP_VERSION}.bin

echo "$(pwd)"
cp ${APP_BIN_NAME}_${APP_VERSION}.bin ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}.bin
cp ${APP_BIN_NAME}_${APP_VERSION}_crc.bin ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_UA_${APP_VERSION}.bin
cp ${APP_BIN_NAME}_QIO_${APP_VERSION}.bin ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_QIO_${APP_VERSION}.bin
#cp ${APP_BIN_NAME}_${APP_VERSION}.map ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}.map
	
grep "ty_segb_start_addr" -r ${APP_BIN_NAME}_${APP_VERSION}.map | cut -f 1 -d ' '
B_OFFSET=$(grep "ty_segb_start_addr" -r ${APP_BIN_NAME}_${APP_VERSION}.map | awk '{print $1}' | sed 's/0x0*//' |  tr a-z A-Z)
echo $B_OFFSET
B_START_ADDR=$(echo "ibase=16; $B_OFFSET" |bc)
echo $B_OFFSET $B_START_ADDR
		
#${PYTHON} format_up_bin.py ${APP_BIN_NAME}_${APP_VERSION}.bin ${APP_BIN_NAME}_UG_${APP_VERSION}.bin 0xCF000 0x5000 0x0 0x1000 18D0 0x0 $B_START_ADDR 0x200002 0xA5C0
${PYTHON} format_up_bin.py ${APP_BIN_NAME}_${APP_VERSION}.bin ${APP_BIN_NAME}_ug_${APP_VERSION}.bin 0x1D1000  10000 0 1000 18D0 $B_START_ADDR
./diff2ya ${APP_BIN_NAME}_ug_${APP_VERSION}.bin ${APP_BIN_NAME}_ug_${APP_VERSION}.bin ${APP_BIN_NAME}_UG_${APP_VERSION}.bin 0

cp ${APP_BIN_NAME}_UG_${APP_VERSION}.bin ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_UG_${APP_VERSION}.bin

echo "*************************************************************************"
echo "*************************************************************************"
echo "*************************************************************************"
echo "*********************${APP_BIN_NAME}_$APP_VERSION.bin********************"
echo "*************************************************************************"
echo "**********************COMPILE SUCCESS************************************"
echo "*************************************************************************"

FW_NAME=$APP_NAME
if [ -n $CI_IDENTIFIER ]; then
        FW_NAME=$CI_IDENTIFIER
fi

if [ -z $CI_PACKAGE_PATH ]; then
    echo "not is ci build"
else
	mkdir -p ${CI_PACKAGE_PATH}

   cp ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_UG_${APP_VERSION}.bin ${CI_PACKAGE_PATH}/$FW_NAME"_UG_"$APP_VERSION.bin
   cp ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_UA_${APP_VERSION}.bin ${CI_PACKAGE_PATH}/$FW_NAME"_UA_"$APP_VERSION.bin
   cp ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_QIO_${APP_VERSION}.bin ${CI_PACKAGE_PATH}/$FW_NAME"_QIO_"$APP_VERSION.bin
   cp ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}.asm ${CI_PACKAGE_PATH}/$FW_NAME"_"$APP_VERSION.asm
   cp ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}.axf ${CI_PACKAGE_PATH}/$FW_NAME"_"$APP_VERSION.axf
   cp ../../${APP_PATH}/$APP_BIN_NAME/output/$APP_VERSION/${APP_BIN_NAME}_${APP_VERSION}.map ${CI_PACKAGE_PATH}/$FW_NAME"_"$APP_VERSION.map
   
fi

rm ${APP_BIN_NAME}_${APP_VERSION}.bin
#rm ${APP_BIN_NAME}_${APP_VERSION}_ua.bin
rm ${APP_BIN_NAME}_${APP_VERSION}_crc.bin
rm ${APP_BIN_NAME}_UG_${APP_VERSION}.bin
rm ${APP_BIN_NAME}_QIO_${APP_VERSION}.bin
rm ${APP_BIN_NAME}_${APP_VERSION}.out
rm ${APP_BIN_NAME}_${APP_VERSION}.map

exit




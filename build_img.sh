#!/bin/bash

starttime=`date +'%Y-%m-%d %H:%M:%S'`
BUILD_DIR=~/Image_X64
path=$(pwd)

echo "Build ipq image"
if [ ! -d $path/bin/ipq/img_x64/ ];then
	mkdir $path/bin/ipq/img_x64
fi

if [ ! -d ../common/build/ipq_x64 ];then
	echo "[ipq_x64] folder not found"
	exit
fi
if [ "$1" == "dts" ];then
	echo "make targer install"
	make target/linux/install V=s 
elif [ "$1" == "make" ];then
	echo "make V=s"
	make V=s 
elif [ "$1" == "make4" ];then
	echo "make -j4 V=s"
	make -j4 V=s 
elif [ "$1" == "ssdk" ];then
	echo "make ssdk"
	make package/qca-ssdk/clean 
	make package/qca-ssdk/compile V=s 
	endtime=`date +'%Y-%m-%d %H:%M:%S'`
	start_seconds=$(date --date="$starttime" +%s);
	end_seconds=$(date --date="$endtime" +%s);
	echo "Run time£º "$((end_seconds-start_seconds))"s"
	exit
fi

tim=$(date "+%m%d_%H%M%S")
cp bin/ipq/openwrt* ../common/build/ipq_x64/  &&
cp bin/ipq/dtbs/qcom-ipq6018-cp01* ../common/build/ipq_x64/  &&

cd ../common/build  &&

export BLD_ENV_BUILD_ID=P  &&

python update_common_info.py &&

echo "Copy bin/* to $path/bin/ipq/img_x64"

#cp bin/emmc-ipq6018_64-apps.img $path/bin/ipq/img_x64/SLK-R690_V2-$tim-sysupgrade.bin
cp bin/emmc-ipq6018_64-apps.img $path/bin/ipq/img_x64/SLK-RT990_HV1.2-FV1.0.9-$tim-sysupgrade.bin
#cp bin/emmc-ipq6018_64-single.img $path/bin/ipq/img_x64/SLK-R690_SFP11.4_HV1.1_$tim-factory.bin
#cp bin/emmc-ipq6018_64-apps.img $path/bin/ipq/img_x64/
#cp bin/emmc-ipq6018_64-single.img $path/bin/ipq/img_x64/

ls $path/bin/ipq/img_x64/ 
	endtime=`date +'%Y-%m-%d %H:%M:%S'`
	start_seconds=$(date --date="$starttime" +%s);
	end_seconds=$(date --date="$endtime" +%s);
	echo "Run time:"$((end_seconds-start_seconds))"s"

echo "Build END!"

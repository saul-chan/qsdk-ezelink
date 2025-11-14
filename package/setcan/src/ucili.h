/**********************************************************
*  file: ucili.h
*  purpose: uci c call
*  author: arvik
*  blog: http://blog.csdn.net/u012819339
*  email: 1216601195@qq.com
***********************************************************/

#ifndef _UCILI_H_
#define _UCILI_H_

#include <uci.h>
//#include "/home/qsdk/SLK-R690/slk-rt990/staging_dir/target-aarch64_cortex-a53_musl-1.1.16/usr/include/uci.h"


/*
设置uci配置项 , 保存并且提交更改到文件  
arg: 设置参数
    eg. 
        wireless.@wifi-iface[0]=wifi-iface
        wireless.radio0.path=platform/ar934x_wmac
        wireless.radio0.newabc=arvik
返回值：
成功返回UCI_OK, 失败返回其它值
*/
int uci_set_str(const char *arg);



/*插入字符串*/
void insert_string(char *str, char *to_insert, int pos);     //插入字符串

/*
获取uci配置项  
arg: 获取该参数下的值
    eg. 
        wireless.@wifi-iface[0]
        wireless.radio0.path
out: 获取的值存储区

返回值：
成功返回UCI_OK, 失败返回其它值
*/
int uci_get_str(char *arg,char *num, char *out);



#endif 

#include <stdio.h>      /*标准输入输出定义*/  
#include <stdlib.h>     /*标准函数库定义*/  
#include <unistd.h>     /*Unix 标准函数定义*/  
#include <sys/types.h>    
#include <sys/stat.h>     
#include <fcntl.h>      /*文件控制定义*/  
#include <termios.h>    /*PPSIX 终端控制定义*/  
#include <poll.h>
#include <errno.h>      /*错误号定义*/    
#include <unistd.h>     
#include <stdio.h>     
#include <termios.h>     
#include <fcntl.h>     
#include <string.h>     
#include <time.h>     
#include <time.h>     
#include "ucili.h"
    
char uart_baud[50];
char can_baud[50];
char enable_filter[10];
char filter_mode[50];
char filter_code[50];
char acceptance_code0[100];
char acceptance_code1[100];
char acceptance_code2[100];
char acceptance_code3[100];
char acceptance_code4[100];
char acceptance_code5[100];
char conversion_mode[50];
char conversion_direction[50];
char frame_interval[50];
char frame_info_to_uart[50];
char frame_id_to_uart[50];
char frame_send_type[50];
char can_id_send[100];
char can_id_length[50];
char can_id_saddr[100];
char frame_head[100];
char frame_tail[100];

int speed_arr[] = { B115200, B9600, };    
int name_arr[] = {115200, 9600, };    
char device[100] = "/dev/ttyUSB0";
char sendstr[1024];
int baud;
int count=0;
 
/*int uci_get(char *cmd,char *buf)
{
	FILE *fp;
	//sprintf(s[0],"uci -q get nport.@port%d[0].baud",prots);
	if((fp=popen(cmd,"r"))==NULL)
	{
		perror("popen error");
		//return -2;
	}
	else
	{
		memset(buff,0,sizeof(buff));
		while(fgets(buff,sizeof(buff),fp)!=NULL)
		{
			//printf("msg:%s",remsg);
		}
		buff[strlen(buff)-1]='\0';
	}
	pclose(fp);
}*/
 
/*-----------------------------------------------------------------------------  
  函数名:      set_speed  
  参数:        int fd ,int speed  
  返回值:      void  
  描述:        设置fd表述符的串口波特率  
 *-----------------------------------------------------------------------------*/    
void set_speed(int fd ,int speed)    
{    
    struct termios opt;    
    int i;    
    int status;    
    
    tcgetattr(fd,&opt);    
    for(i = 0;i < sizeof(speed_arr)/sizeof(int);i++)    
    {    
        if(speed == name_arr[i])                        //找到标准的波特率与用户一致     
        {    
            tcflush(fd,TCIOFLUSH);                      //清除IO输入和输出缓存     
            cfsetispeed(&opt,speed_arr[i]);         //设置串口输入波特率     
            cfsetospeed(&opt,speed_arr[i]);         //设置串口输出波特率     
    
            status = tcsetattr(fd,TCSANOW,&opt);    //将属性设置到opt的数据结构中，并且立即生效     
            if(status != 0)    
                perror("tcsetattr fd:");                //设置失败     
            return ;    
        }    
        tcflush(fd,TCIOFLUSH);                          //每次清除IO缓存     
    }    
}    
/*-----------------------------------------------------------------------------  
  函数名:      set_parity  
  参数:        int fd  
  返回值:      int  
  描述:        设置fd表述符的奇偶校验  
 *-----------------------------------------------------------------------------*/    
int set_parity(int fd)    
{    
    struct termios opt;    
    
    if(tcgetattr(fd,&opt) != 0)                 //或许原先的配置信息     
    {    
        perror("Get opt in parity error:");    
        return -1;    
    }    
    
    /*通过设置opt数据结构，来配置相关功能，以下为八个数据位，不使能奇偶校验*/    
    opt.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP    
                | INLCR | IGNCR | ICRNL | IXON);    
    opt.c_oflag &= ~OPOST;    
    opt.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);    
    opt.c_cflag &= ~(CSIZE | PARENB);    
    opt.c_cflag |= CS8;    
    
    tcflush(fd,TCIFLUSH);                           //清空输入缓存     
    
    if(tcsetattr(fd,TCSANOW,&opt) != 0)    
    {    
        perror("set attr parity error:");    
        return -1;    
    }    
    
    return 0;    
}    
/*-----------------------------------------------------------------------------  
  函数名:      serial_init  
  参数:        char *dev_path,int speed,int is_block  
  返回值:      初始化成功返回打开的文件描述符  
  描述:        串口初始化，根据串口文件路径名，串口的速度，和串口是否阻塞,block为1表示阻塞  
 *-----------------------------------------------------------------------------*/    
int serial_init(char *dev_path,int speed,int is_block)    
{    
    int fd;    
    int flag;    
    
    flag = 0;    
    flag |= O_RDWR;                     //设置为可读写的串口属性文件     
    if(is_block == 0)    
        flag |=O_NONBLOCK;              //若为0则表示以非阻塞方式打开     
    
    fd = open(dev_path,flag);               //打开设备文件     
    if(fd < 0)    
    {    
        perror("Open device file err:");    
        close(fd);    
        return -1;    
    }    
    
    /*打开设备文件后，下面开始设置波特率*/ 
	printf("baud:%d\n",speed);	
    set_speed(fd,speed);                //考虑到波特率可能被单独设置，所以独立成函数     
    
    /*设置奇偶校验*/    
    if(set_parity(fd) != 0)    
    {    
        perror("set parity error:");    
        close(fd);                      //一定要关闭文件，否则文件一直为打开状态     
        return -1;    
    }    
    
    return fd;    
}    
/*-----------------------------------------------------------------------------  
  函数名:      serial_send  
  参数:        int fd,char *str,unsigned int len  
  返回值:      发送成功返回发送长度，否则返回小于0的值  
  描述:        向fd描述符的串口发送数据，长度为len，内容为str  
 *-----------------------------------------------------------------------------*/    
int serial_send(int fd,char *str,unsigned int len)    
{    
    int ret;    
    
    // if(len > strlen(str))                    //判断长度是否超过str的最大长度     
        // len = strlen(str);    
    //int i;
	// for(i=0;i<len;i++)
		// printf("%02X ",str[i]);
	// printf("\n");
    ret = write(fd,str,len);    
    if(ret < 0)    
    {    
        perror("serial send err:");    
        return -1;    
    }    
    
    return ret;    
}    
    
/*-----------------------------------------------------------------------------  
  函数名:      serial_read  
  参数:        int fd,char *str,unsigned int len,unsigned int timeout  
  返回值:      在规定的时间内读取数据，超时则退出，超时时间为ms级别  
  描述:        向fd描述符的串口接收数据，长度为len，存入str，timeout 为超时时间  
 *-----------------------------------------------------------------------------*/    
int serial_read(int fd, char *str, unsigned int len, unsigned int timeout)    
{    
    fd_set rfds;    
    struct timeval tv;    
    int ret;                                //每次读的结果     
    int sret;                               //select监控结果     
    int readlen = 0;                        //实际读到的字节数     
    char * ptr;    
    
    ptr = str;                          //读指针，每次移动，因为实际读出的长度和传入参数可能存在差异     
    
    FD_ZERO(&rfds);                     //清除文件描述符集合     
    FD_SET(fd,&rfds);                   //将fd加入fds文件描述符，以待下面用select方法监听     
    
    /*传入的timeout是ms级别的单位，这里需要转换为struct timeval 结构的*/    
    tv.tv_sec  = timeout / 1000;    
    tv.tv_usec = (timeout%1000)*1000;    
    
    /*防止读数据长度超过缓冲区*/    
    //if(sizeof(&str) < len)     
    //  len = sizeof(str);     
    
    
    /*开始读*/    
    while(readlen < len)    
    {    
        sret = select(fd+1,&rfds,NULL,NULL,&tv);        //检测串口是否可读     
    
        if(sret == -1)                              //检测失败     
        {    
            perror("select:");    
            break;    
        }    
        else if(sret > 0)                         
        {    
            ret = read(fd,ptr,1);    
            if(ret < 0)    
            {    
                perror("read err:");    
                break;    
            }    
            else if(ret == 0)    
                break;    
    
            readlen += ret;                             //更新读的长度     
            ptr     += ret;                             //更新读的位置     
        }    
        else                                                    //超时     
        {    
			//printf("timeout!\n");    
            break;    
        }    
    }    
    //printf("break!\n");
    return readlen;    
}    
/*-----------------------------------------------------------------------------  
  函数名:      get_data  
  参数:       
  返回值:   
  描述:        
 *-----------------------------------------------------------------------------*/    
int send_cmd()
{
    int fd;
    struct termios options;
    char buf[4096];
    int bytesWritten,bytes_read;
    char hex[3];
    int i;
 
    // 打开串口设备
    fd = open(device, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1) {
        perror("open_port: Unable to open serial port - ");
        return(-1);
    }
 
    // 获取并配置串口选项
    tcgetattr(fd, &options);
    cfsetispeed(&options, B9600); // 输入波特率
    cfsetospeed(&options, B9600); // 输出波特率
    options.c_cflag |= (CLOCAL | CREAD); // 开启接收
    options.c_cflag &= ~CSIZE; // 清除当前数据位设置
    options.c_cflag |= CS8;    // 8位数据位
    options.c_cflag &= ~PARENB; // 关闭校验位
    options.c_cflag &= ~CSTOPB; // 1位停止位
	options.c_iflag &= ~ (IXON | IXOFF | IXANY);
	options.c_iflag &= ~ (INLCR | ICRNL | IGNCR);
	options.c_oflag &= ~(ONLCR | OCRNL);
	options.c_lflag &= ~ (ICANON | ECHO | ECHOE | ISIG);
	options.c_oflag &= ~ OPOST;
    tcsetattr(fd, TCSANOW, &options);
	tcflush(fd, TCIFLUSH);
	fcntl(fd, F_SETFL, 0);
	struct pollfd fds;
    fds.fd = fd;
    fds.events = POLLIN; // 需要监听的事件 - 输入可读
	
	bytesWritten = write(fd, sendstr, sizeof(sendstr));
    if (bytesWritten < 0) {
        perror("write: ");
        return(-1);
    }
	
	printf("echo:");
	if (fds.revents & POLLIN) { // 有数据可读
		bytes_read = read(fd, buf, sizeof(buf) - 1);
		//bytes_read = read(fd, buf, sizeof(buf));
		printf("bytes_read=====%d\n",bytes_read);
	
		if (bytes_read > 0) {
			// 将读取到的数据转换为16进制字符串
			for (i = 0; i < bytes_read; i++) {
				snprintf(hex, sizeof(hex), "%02X", buf[i] & 0xFF);
				printf("%s ", hex);
			}
			
		}
	}
	printf("\n");
    close(fd); 
	
	return 1;
}
/*-----------------------------------------------------------------------------  
  函数名:      getBcc  
  参数:        uint8_t *data, uint16_t length  
  返回值:      BCC校验码  
  描述:        16进制字符串的异或结果  
 *-----------------------------------------------------------------------------*/  
uint8_t getBcc(uint8_t *data, uint16_t length)
{
    uint8_t i;
    uint8_t bcc = 0;        // Initial value
#if 1
	while(length--)
	{
		bcc ^= *data++;
	}		
#else
	for ( i = 0; i < length; i++ )
	{
		bcc ^= data[i];        // crc ^= *data;
	}
#endif	
    return bcc;
}
/*-----------------------------------------------------------------------------  
  函数名:      CheckSum  
  参数:        uint8_t *Buf,uint8_t Len  
  返回值:      校验码  
  描述:        作废版本  
 *-----------------------------------------------------------------------------*/  
int8_t CheckSum(uint8_t *Buf,uint8_t Len)
{
	uint8_t i =0;
	uint8_t sum =0;
	uint8_t checksum =0;
	for(i=0; i<Len; i++)
	{
		sum += *Buf++;
	}
	checksum = sum &0xff;
	return checksum; 
}
/*-----------------------------------------------------------------------------  
  函数名:      pubStrDelAllSpace  
  参数:        char *sStr  
  返回值:      空  
  描述:        清空字符串中的空格  
 *-----------------------------------------------------------------------------*/ 
void pubStrDelAllSpace(char *sStr)  
{  
    int len,k,i;  
    if (sStr == NULL)  
        return;  
    len = strlen(sStr);  
    k = 0;  
    for (i=0; i<len; i++)  
    {  
        if ((sStr[i] != ' ')&&(sStr[i] != '\n'))  
        {  
           sStr[k]=sStr[i];  
           k++;  
        }  
    }  
    sStr[k]='\0';  
    return;  
} 
/*-----------------------------------------------------------------------------  
  函数名:      StringToHex  
  参数:        char* str, unsigned char* out, int* outlen  
  返回值:      转码后的字符串长度  
  描述:        16进制的ACII字符串转HEX字符串  
 *-----------------------------------------------------------------------------*/ 
int StringToHex(char* str, unsigned char* out, int* outlen)
{
	char* p = str;
	char high = 0, low = 0;
	int tmplen = strlen(p), cnt = 0;
	tmplen = strlen(p);
	while (cnt < (tmplen / 2))
	{
		high = ((*p > '9') && ((*p <= 'F') || (*p <= 'f'))) ? *p - 48 - 7 : *p - 48;
		low = (*(++p) > '9' && ((*p <= 'F') || (*p <= 'f'))) ? *(p)-48 - 7 : *(p)-48;
		out[cnt] = ((high & 0x0f) << 4 | (low & 0x0f));
		p++;
		cnt++;
	}
	if (tmplen % 2 != 0) out[cnt] = ((*p > '9') && ((*p <= 'F') || (*p <= 'f'))) ? *p - 48 - 7 : *p - 48;

	if (outlen != NULL) *outlen = tmplen / 2 + tmplen % 2;
	return tmplen / 2 + tmplen % 2;
}
/*-----------------------------------------------------------------------------  
  函数名:      read_config  
  参数:        空
  返回值:      空  
  描述:        通过UCI读取config文档  
 *-----------------------------------------------------------------------------*/ 
void read_config(char* num)
{
	char cmd[500];
	
	int ret = -1;
	memset(uart_baud,0,sizeof(uart_baud));
	//printf("%s\n",num);
	ret = uci_get_str("nport.@ttyCAN[0].uart_baud",num,uart_baud);
	if(ret != UCI_OK)
	{
		memset(uart_baud,0,sizeof(uart_baud));
		sprintf(uart_baud,"115200");
	}
	memset(can_baud,0,sizeof(can_baud));
	ret = uci_get_str("nport.@ttyCAN[0].can_baud",num,can_baud);
	if(ret != UCI_OK)
	{
		memset(can_baud,0,sizeof(can_baud));
		sprintf(can_baud,"01");
	}
	memset(can_baud,0,sizeof(can_baud));
	ret = uci_get_str("nport.@ttyCAN[0].can_baud",num,can_baud);
	if(ret != UCI_OK)
	{
		memset(can_baud,0,sizeof(can_baud));
		sprintf(can_baud,"01");
	}
	memset(enable_filter,0,sizeof(enable_filter));
	ret = uci_get_str("nport.@ttyCAN[0].enable_filter",num,enable_filter);
	if(ret != UCI_OK)
	{
		memset(enable_filter,0,sizeof(enable_filter));
		sprintf(enable_filter,"00");
	}
		memset(filter_mode,0,sizeof(filter_mode));
		ret = uci_get_str("nport.@ttyCAN[0].filter_mode",num,filter_mode);
		if(ret != UCI_OK)
		{
			//printf
		}
		memset(filter_code,0,sizeof(filter_code));
		ret = uci_get_str("nport.@ttyCAN[0].filter_code",num,filter_code);
		if(ret != UCI_OK)
		{
			memset(filter_code,0,sizeof(filter_code));
			sprintf(filter_code,"FF FF FF FF");
		}
		memset(acceptance_code0,0,sizeof(acceptance_code0));
		ret = uci_get_str("nport.@ttyCAN[0].acceptance_code0",num,acceptance_code0);
		if(ret != UCI_OK)
		{
			memset(acceptance_code0,0,sizeof(acceptance_code0));
			sprintf(acceptance_code0,"00 00 00 00");
		}
		memset(acceptance_code1,0,sizeof(acceptance_code1));
		ret = uci_get_str("nport.@ttyCAN[0].acceptance_code1",num,acceptance_code1);
		if(ret != UCI_OK)
		{
			memset(acceptance_code1,0,sizeof(acceptance_code1));
			sprintf(acceptance_code1,"00 00 00 00");
		}
		memset(acceptance_code2,0,sizeof(acceptance_code2));
		ret = uci_get_str("nport.@ttyCAN[0].acceptance_code2",num,acceptance_code2);
		if(ret != UCI_OK)
		{
			memset(acceptance_code2,0,sizeof(acceptance_code2));
			sprintf(acceptance_code2,"00 00 00 00");
		}
		memset(acceptance_code3,0,sizeof(acceptance_code3));
		ret = uci_get_str("nport.@ttyCAN[0].acceptance_code3",num,acceptance_code3);
		if(ret != UCI_OK)
		{
			memset(acceptance_code3,0,sizeof(acceptance_code3));
			sprintf(acceptance_code3,"00 00 00 00");
		}
		memset(acceptance_code4,0,sizeof(acceptance_code4));
		ret = uci_get_str("nport.@ttyCAN[0].acceptance_code4",num,acceptance_code4);
		if(ret != UCI_OK)
		{
			memset(acceptance_code4,0,sizeof(acceptance_code4));
			sprintf(acceptance_code4,"00 00 00 00");
		}
		memset(acceptance_code5,0,sizeof(acceptance_code5));
		ret = uci_get_str("nport.@ttyCAN[0].acceptance_code5",num,acceptance_code5);
		if(ret != UCI_OK)
		{
			memset(acceptance_code5,0,sizeof(acceptance_code5));
			sprintf(acceptance_code5,"00 00 00 00");
		}
	//}
	memset(conversion_mode,0,sizeof(conversion_mode));
	ret = uci_get_str("nport.@ttyCAN[0].conversion_mode",num,conversion_mode);
	if(ret != UCI_OK)
	{
		memset(conversion_mode,0,sizeof(conversion_mode));
		sprintf(conversion_mode,"01");
	}
	memset(conversion_direction,0,sizeof(conversion_direction));
	ret = uci_get_str("nport.@ttyCAN[0].conversion_direction",num,conversion_direction);
	if(ret != UCI_OK)
	{
		memset(conversion_direction,0,sizeof(conversion_direction));
		sprintf(conversion_direction,"00");
	}
	memset(frame_interval,0,sizeof(frame_interval));
	ret = uci_get_str("nport.@ttyCAN[0].frame_interval",num,frame_interval);
	if(ret != UCI_OK)
	{
		memset(frame_interval,0,sizeof(frame_interval));
		sprintf(frame_interval,"02");
	}
	memset(frame_id_to_uart,0,sizeof(frame_id_to_uart));
	ret = uci_get_str("nport.@ttyCAN[0].frame_id_to_uart",num,frame_id_to_uart);
	if(ret != UCI_OK)
	{
		memset(frame_id_to_uart,0,sizeof(frame_id_to_uart));
		sprintf(frame_id_to_uart,"00");
	}
	memset(frame_info_to_uart,0,sizeof(frame_info_to_uart));
	ret = uci_get_str("nport.@ttyCAN[0].frame_info_to_uart",num,frame_info_to_uart);
	if(ret != UCI_OK)
	{
		memset(frame_info_to_uart,0,sizeof(frame_info_to_uart));
		sprintf(frame_info_to_uart,"00");
	}
	memset(frame_send_type,0,sizeof(frame_send_type));
	ret = uci_get_str("nport.@ttyCAN[0].frame_send_type",num,frame_send_type);
	if(ret != UCI_OK)
	{
		memset(frame_send_type,0,sizeof(frame_send_type));
		sprintf(frame_send_type,"08");
	}
	if(strstr(frame_send_type,"08"))
	{
		memset(can_id_send,0,sizeof(can_id_send));
		ret = uci_get_str("nport.@ttyCAN[0].can_id_send2",num,can_id_send);
		if(ret != UCI_OK)
		{
			memset(can_id_send,0,sizeof(can_id_send));
			sprintf(can_id_send,"00 00 00 00");
		}
	}
	else if(strstr(frame_send_type,"00"))
	{
		memset(can_id_send,0,sizeof(can_id_send));
		ret = uci_get_str("nport.@ttyCAN[0].can_id_send1",num,can_id_send);
		if(ret != UCI_OK)
		{
			memset(can_id_send,0,sizeof(can_id_send));
			sprintf(can_id_send,"00 00 00 00");
		}
	}
	memset(can_id_length,0,sizeof(can_id_length));
	ret = uci_get_str("nport.@ttyCAN[0].can_id_length",num,can_id_length);
	if(ret != UCI_OK)
	{
		memset(can_id_length,0,sizeof(can_id_length));
		sprintf(can_id_length,"01");
	}
	memset(can_id_saddr,0,sizeof(can_id_saddr));
	ret = uci_get_str("nport.@ttyCAN[0].can_id_saddr",num,can_id_saddr);
	if(ret != UCI_OK)
	{
		memset(can_id_saddr,0,sizeof(can_id_saddr));
		sprintf(can_id_saddr,"00");
	}
	memset(frame_head,0,sizeof(frame_head));
	ret = uci_get_str("nport.@ttyCAN[0].frame_head",num,frame_head);
	if(ret != UCI_OK)
	{
		memset(frame_head,0,sizeof(frame_head));
		sprintf(frame_head,"00");
	}
	memset(frame_tail,0,sizeof(frame_tail));
	ret = uci_get_str("nport.@ttyCAN[0].frame_tail",num,frame_tail);
	if(ret != UCI_OK)
	{
		memset(frame_tail,0,sizeof(frame_tail));
		sprintf(frame_tail,"00");
	}
	//printf("%s",uart_baud);
}
/*-----------------------------------------------------------------------------  
  函数名:      formatsend  
  参数:        空
  返回值:      空  
  描述:        按照CSM300(A)的写配置命令帧数据域定义格式化配置命令  
 *-----------------------------------------------------------------------------*/ 
void formatsend()
{
	char out[50];
	int outlen=0;
	int cnt;
	char bccVal = 0x00;
	bool isOK;
	int Nibb;
	sendstr[count++]=0xF7;
	sendstr[count++]=0xF8;
	sendstr[count++]=0x01;
	sendstr[count++]=0x3C;
	if(strstr(uart_baud,"115200"))
		sendstr[count++]=0x01;
	else if(strstr(uart_baud,"57600"))
		sendstr[count++]=0x02;
	else if(strstr(uart_baud,"38400"))
		sendstr[count++]=0x03;
	else if(strstr(uart_baud,"19200"))
		sendstr[count++]=0x04;
	else if(strstr(uart_baud,"14400"))
		sendstr[count++]=0x05;
	else if(strstr(uart_baud,"9600"))
		sendstr[count++]=0x06;
	else if(strstr(uart_baud,"4800"))
		sendstr[count++]=0x07;
	else if(strstr(uart_baud,"2400"))
		sendstr[count++]=0x08;
	else if(strstr(uart_baud,"1200"))
		sendstr[count++]=0x09;
	else if(strstr(uart_baud,"600"))
		sendstr[count++]=0x0A;
	else if(strstr(uart_baud,"300"))
		sendstr[count++]=0x0B;
	else if(strstr(uart_baud,"128000"))
		sendstr[count++]=0x0C;
	else if(strstr(uart_baud,"230400"))
		sendstr[count++]=0x0D;
	else if(strstr(uart_baud,"256000"))
		sendstr[count++]=0x0E;
	else if(strstr(uart_baud,"460800"))
		sendstr[count++]=0x0F;
	else if(strstr(uart_baud,"921600"))
		sendstr[count++]=0x10;
	else
		sendstr[count++]=0x01;
	
	sendstr[count++]=0x08;
	
	sendstr[count++]=0x01;
	
	sendstr[count++]=0x00;
	
	if(strstr(can_baud,"01"))
		sendstr[count++]=0x01;
	else if(strstr(can_baud,"02"))
		sendstr[count++]=0x02;
	else if(strstr(can_baud,"03"))
		sendstr[count++]=0x03;
	else if(strstr(can_baud,"04"))
		sendstr[count++]=0x04;
	else if(strstr(can_baud,"05"))
		sendstr[count++]=0x05;
	else if(strstr(can_baud,"06"))
		sendstr[count++]=0x06;
	else if(strstr(can_baud,"07"))
		sendstr[count++]=0x07;
	else if(strstr(can_baud,"08"))
		sendstr[count++]=0x08;
	else if(strstr(can_baud,"09"))
		sendstr[count++]=0x09;
	else if(strstr(can_baud,"0A"))
		sendstr[count++]=0x0A;
	else if(strstr(can_baud,"0B"))
		sendstr[count++]=0x0B;
	else if(strstr(can_baud,"0C"))
		sendstr[count++]=0x0C;
	else if(strstr(can_baud,"0D"))
		sendstr[count++]=0x0D;
	else if(strstr(can_baud,"0E"))
		sendstr[count++]=0x0E;
	else if(strstr(can_baud,"0F"))
		sendstr[count++]=0x0F;
	else
		sendstr[count++]=0x01;
	
	sendstr[count++]=0x00;
	
	sendstr[count++]=0x00;
	
	sendstr[count++]=0x00;
	
	pubStrDelAllSpace(enable_filter);
	StringToHex(enable_filter, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(filter_mode);
	StringToHex(filter_mode, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(filter_code);
	StringToHex(filter_code, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(acceptance_code0);
	StringToHex(acceptance_code0, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(acceptance_code1);
	StringToHex(acceptance_code1, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	for (cnt = 0; cnt < 4; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = 0xFF;
	}
	
	pubStrDelAllSpace(acceptance_code2);
	StringToHex(acceptance_code2, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(acceptance_code3);
	StringToHex(acceptance_code3, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(acceptance_code4);
	StringToHex(acceptance_code4, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(acceptance_code5);
	StringToHex(acceptance_code5, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(conversion_mode);
	StringToHex(conversion_mode, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(conversion_direction);
	StringToHex(conversion_direction, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(frame_interval);
	StringToHex(frame_interval, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(frame_info_to_uart);
	StringToHex(frame_info_to_uart, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(frame_id_to_uart);
	StringToHex(frame_id_to_uart, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(frame_send_type);
	StringToHex(frame_send_type, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(can_id_send);
	StringToHex(can_id_send, out, &outlen);
	for (cnt = 0; cnt < outlen; cnt++)
	{
		//printf("%02X ", out[cnt]);
		sendstr[count++] = out[cnt];
	}
	
	pubStrDelAllSpace(can_id_length);
	StringToHex(can_id_length, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(can_id_saddr);
	StringToHex(can_id_saddr, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(frame_head);
	StringToHex(frame_head, out, &outlen);
	sendstr[count++] = out[0];
	
	pubStrDelAllSpace(frame_tail);
	StringToHex(frame_tail, out, &outlen);
	sendstr[count++] = out[0];
	
	sendstr[count++] = 0x0F;
	
	sendstr[count++] = 0X05;
	
	sendstr[count++] = 0X01;
	
	sendstr[count++] = 0X01;
	
	sendstr[count++] = getBcc(sendstr,count);
	printf("send:");
	
}

void cmd_recieve_str(char *cmd, char *respond)
{
    FILE * p_file = NULL;
	char msg[1024];
	memset(msg,0,sizeof(msg));
	char tmp_cmd[1024];
	memset(tmp_cmd,0,sizeof(tmp_cmd));
	int len = 0;
	// 使用popen函数则用pclose 关闭文件
	sprintf(tmp_cmd,"%s | awk '{printf$0}' | sed 's/[[:space:]]*$//'",cmd);
    if((p_file=popen(tmp_cmd,"r"))==NULL)
    {
        perror("popen error");
        //return -2;
    }
    else
    {
        while(fgets(msg,sizeof(msg),p_file)!=NULL)
        {
            //printf("msg:%s",msg);
			if(respond != NULL)
			{
				//printf("msg:%s",msg);
				strncat(respond,msg,sizeof(msg));
			}
        }
		if(respond != NULL)
			respond[strlen(respond)]='\0';
    }
	pclose(p_file);
}

int main(int argc, char *argv[])  
{
	//重定向device
	char command[500];
	char tmp_buff[500];
/* 	memset(tmp_buff,0,sizeof(tmp_buff));
	cmd_recieve_str("ls -l /sys/bus/usb-serial/devices/ | grep '3-1.2/' | awk -F '/' '{print $NF}' | xargs echo -n | sed 's/[[:space:]]//g'",tmp_buff);*/
	printf("%s-----%s\n",argv[0],argv[1]);
	memset(device,0,sizeof(device)); 
	if(strcmp(argv[1],"1")==0)
	{
		sprintf(device,"/dev/%s","ttyMSM2");
	}
	if(strcmp(argv[1],"2")==0)
	{
		sprintf(device,"/dev/%s","ttyMSM3");
	}
	memset(command,0,sizeof(command));
	sprintf(command,"nport.@ttyCAN%s[0].device=%s",argv[1],device);
	uci_set_str(command);
	system("uci commit nport");
	read_config(argv[1]);
	formatsend();
	int cnt;
	for(cnt=0;cnt<count;cnt++)
		printf("%02X ",sendstr[cnt]);
	printf("\n");
	send_cmd();
	
	return 0;
}    
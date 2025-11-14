#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>
#include<termios.h>
#include<errno.h>   
#include <string.h>     
#include <time.h>  
#include <sys/socket.h>  
#include <netinet/in.h>  
#include <arpa/inet.h>  
#include <netinet/tcp.h>
#include <netdb.h>

#include <stdbool.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <mtd/mtd-user.h>
#include <sys/mman.h>
#include <linux/types.h>

char *order(char* order)                     //使用linux命令并返回结果值
{
	FILE * fp;
    static char buffer[80];
    memset(buffer,0,80);
    fp=popen(order,"r");
    fgets(buffer,sizeof(buffer),fp);
    fclose(fp);
	buffer[strlen(buffer) - 1] = '\0';
	return buffer;
}

int nhx_set_mac(char *mtd_index, char *mac,int start, int size)				//设置MAC地址
{
	char mtd[PATH_MAX];
	int fd;
	char *mmap_area = MAP_FAILED;
	struct mtd_info_user mtdInfo;
	int mtdsize = 0;
	int flag=0;
	memset(mtd, 0, sizeof(mtd));
	
	
	if( strcmp(mtd_index,"15") == 0 || strcmp(mtd_index,"22") == 0 )
	{
		sprintf(mtd, "/dev/mmcblk0p%s", mtd_index);
		flag=1;
		goto next;
	}
	
	sprintf(mtd, "/dev/mtd%s", mtd_index);

	fd = open(mtd, O_RDWR | O_SYNC);
	if (fd) {
		if(ioctl(fd, MEMGETINFO, &mtdInfo)) {
			fprintf(stderr, "Could not get MTD device info from %s\n", mtd);
			close(fd);
			return -1;
		}
		close(fd);
	} else {
		return -1;
	}

	memset(mtd, 0, sizeof(mtd));
	sprintf(mtd, "/dev/mtdblock%s", mtd_index);

next:		
	fd = open(mtd, O_RDWR | O_SYNC);
	if (fd) {
		
		if ( flag == 0 )
		mtdsize = mtdInfo.size;
		else
		mtdsize = 262144;
	
		mmap_area = (char *) mmap(
			NULL, mtdsize, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_LOCKED, fd, 0);
	} else {
		fprintf(stderr, "open %s error\n", mtd);
		return -1;
	}

	if(mmap_area != MAP_FAILED) {
#ifdef IPQ40XX
		memcpy(mmap_area + 20486, mac, size);
#else
		memcpy(mmap_area + start, mac, size);
#endif
		msync(mmap_area, mtdsize, MS_SYNC);
		fsync(fd);
		munmap(mmap_area, mtdsize);
	}
	close(fd);
	
	
	
	return 0;
}

int nhx_get_mac(char *mtd_index, char *mac,int start, int size)			//获取MAC地址
{
	char mtd[PATH_MAX];
	int fd;
	char *mmap_area = MAP_FAILED;
	memset(mtd, 0, sizeof(mtd));

	if( strcmp(mtd_index,"15") == 0 || strcmp(mtd_index,"22") == 0 )
		sprintf(mtd, "/dev/mmcblk0p%s", mtd_index);
	else
		sprintf(mtd, "/dev/mtdblock%s", mtd_index);	
	
	fd = open(mtd, O_RDWR | O_SYNC);
	if (fd) {
		mmap_area = (char *) mmap(
			NULL, 0x10000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_LOCKED, fd, 0);
	} else {
		fprintf(stderr, "open %s error\n", mtd);
		return -1;
	}

	if(mmap_area != MAP_FAILED) {
#ifdef IPQ40XX
		memcpy(mac, mmap_area + 20486, size);
#else
		memcpy(mac, mmap_area + start, size);
#endif
		munmap(mmap_area, 0x10000);
	}
	close(fd);

	return 0;
	
}

int macstr_to_hex(unsigned char *hex, const unsigned char *str,int length)				//将字符串改成十六进制字符格式
{
	int i = 0;
	unsigned char c;
	const unsigned char *p;
	if (NULL == hex || NULL == str)
	{
		goto err;
	}

	p = str;

	for (i = 0; i < length; i++)
	{
		printf("p:%s ",p);
		if (*p == '-' || *p == ':')
		{
			p++;
		}
		
		if (*p >= '0' && *p <= '9')
		{
			c  = *p++ - '0';
		}
		else if (*p >= 'a' && *p <= 'z')
		{
			c  = *p++ - 'a' + 0xa;
		}
		else if (*p >= 'A' && *p <= 'Z')
		{
			c  = *p++ - 'A' + 0xa;
		}
		else
		{
			goto err;
		}

		c <<= 4;	/* high 4bits of a byte */

		if (*p >= '0' && *p <= '9')
		{
			c |= *p++ - '0';
		}
		else if (*p >= 'a' && *p <= 'z')
		{
			c |= (*p++ - 'a' + 0xa);
		}
		else if (*p >= 'A' && *p <= 'Z')
		{
			c |= (*p++ - 'A' + 0xa);
		}
		else
		{
			goto err;
		}
		
		hex[i] = c;
		printf("hex[%d]:%02X\n",i,hex[i]);
	}

	return 0;

err:
	return -1;
}

void StringToHex(char *str, unsigned char *strhex)
{
	uint8_t i,cnt=0;
	char *p = str;             //直针p初始化为指向str
	uint8_t len = strlen(str); //获取字符串中的字符个数
	
	while(*p != '\0') {        //结束符判断
		for (i = 0; i < len; i ++)  //循环判断当前字符是数字还是小写字符还是大写字母
		{
			if ((*p >= '0') && (*p <= '9')) //当前字符为数字0~9时
				strhex[cnt] = *p - '0' + 0x30;//转为十六进制
			
			if ((*p >= 'A') && (*p <= 'Z')) //当前字符为大写字母A~Z时
				strhex[cnt] = *p - 'A' + 0x41;//转为十六进制
			
			if ((*p >= 'a') && (*p <= 'z')) //当前字符为小写字母a~z时
				strhex[cnt] = *p - 'a' + 0x61;  //转为十六进制
			if (*p == '-')
				strhex[cnt] = 0x2D;
			p ++;    //指向下一个字符
			cnt ++;  
		}
	}
}

void convertToHexString(const char* hexData, char *result) {
    int length = strlen(hexData) / 3; // 每个十六进制数之间有一个空格，因此除以3获取实际字符长度
    result = malloc((length + 1) * sizeof(char)); // 额外加上终止符号

    int j = 0;
    for (int i = 0; i < strlen(hexData); i += 3) {
        if (hexData[i] == ' ') {
            continue; // 跳过空格字符
        }

        char hex[3];
        strncpy(hex, &hexData[i], 2);
        hex[2] = '\0';
        int decimal = (int)strtol(hex, NULL, 16);
        result[j] = (char)decimal;
        j++;
    }

    result[j] = '\0'; // 添加字符串终止符

    return result;
}

int main(int argc, char* argv[])
{
	char snzone[20];
	unsigned char lsn[20];
	unsigned char SN[20];
	unsigned char SN1[20];
	memset(lsn,0,20);
	memset(SN,0,20);
	memset(SN1,0,20);
	
	if ( !access("/dev/mmcblk0p22",0) )
		strcpy(snzone,"22");
    else if( !access("/dev/mtd7",0) )
        strcpy(snzone,"7"); 
	else
		memset(snzone,0,20);
	
	if(argc == 2 )
	{
		//macstr_to_hex(lsn,argv[1],10);
		StringToHex(argv[1],lsn);
		memcpy(SN,lsn,20);
		printf("写入SN码: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", SN[0], SN[1], SN[2], SN[3], SN[4], SN[5],SN[6],SN[7],SN[8],SN[9],SN[10], SN[11], SN[12], SN[13], SN[14], SN[15],SN[16],SN[17],SN[18],SN[19]);
		nhx_set_mac(snzone, SN,0, 20);
		memset(lsn,0,20);
		nhx_get_mac(snzone, lsn,0, 20);
		printf("当前SN码: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", lsn[0], lsn[1], lsn[2], lsn[3], lsn[4],lsn[5],lsn[6],lsn[7],lsn[8],lsn[9],lsn[10], lsn[11], lsn[12], lsn[13], lsn[14],lsn[15],lsn[16],lsn[17],lsn[18],lsn[19]);
	}
	else{
		nhx_get_mac(snzone, lsn,0, 20);
		printf("当前SN码: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", lsn[0], lsn[1], lsn[2], lsn[3], lsn[4],lsn[5],lsn[6],lsn[7],lsn[8],lsn[9],lsn[10], lsn[11], lsn[12], lsn[13], lsn[14],lsn[15],lsn[16],lsn[17],lsn[18],lsn[19]);
		convertToHexString(lsn,SN1);
		int i=0;
		for(i=0;i<=strlen(SN1);i++)
			printf("%c",SN1[i]);
		
	}

	return 0;
}

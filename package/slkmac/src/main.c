/*
	set ipq4029's mac address v1.0
*/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <mtd/mtd-user.h>
#include <sys/stat.h>
#include <sys/mman.h>

char mtd[20]="/dev/mmcblk0p15";

int nhx_set_mac(int sd, char *mac, int size)
{
	int fd;
	char *mmap_area = MAP_FAILED;
	struct mtd_info_user mtdInfo;
	int mtdsize = 0;

	fd = open(mtd, O_RDWR | O_SYNC);
	if (fd) {
		mtdsize = 262144;
		mmap_area = (char *) mmap(
		
			NULL, mtdsize, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_LOCKED, fd, 0);
	} else {
		fprintf(stderr, "open %s error\n", mtd);
		return -1;
	}

	if(mmap_area != MAP_FAILED) {
		memcpy(mmap_area + sd, mac, size);
		msync(mmap_area, mtdsize, MS_SYNC);
		fsync(fd);
		munmap(mmap_area, mtdsize);
	}
	close(fd);
	return 0;
}

int nhx_get_mac(int sd,char *mac, int size)
{
	int fd;
	char *mmap_area = MAP_FAILED;
	fd = open(mtd, O_RDWR | O_SYNC);
	if (fd) {
		mmap_area = (char *) mmap(
			NULL, 0x10000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_LOCKED, fd, 0);
	} else {
		fprintf(stderr, "open %s error\n", mtd);
		return -1;
	}
	if(mmap_area != MAP_FAILED) {
	memcpy(mac, mmap_area + sd, size);
	munmap(mmap_area, 0x10000);
	}
	close(fd);
	return 0;
}
//对mac地址进行+1;
int mac_add(unsigned char *mac)
{
	for(int i=5;i>=0;i--)
	{
		mac[i]++;
		if(mac[i]==00){
			continue;
		}
		else 
			break;
	}
	return 0;
}

int tolower(int c)  
{  
    if (c >= 'A' && c <= 'F'){   
        return c + 'a' - 'A';
	}		
    else {  
        return c;   
	}		
}
//将字符转化化为相应的数值
int htoi(char s[])
{
	int n=0;
	for (int i=0; s[i]!='\0';++i)  
    {  
		if((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f') || (s[i] >='A' && s[i] <= 'F'))
		{
			if (tolower(s[i]) > '9'){
				n = 16 * n + (10 + tolower(s[i]) - 'a');
			}			
			else{ 
				n = 16 * n + (tolower(s[i]) - '0');  
			}
		}	
		else
          return -1;			
    }  
    return n;  
}	

//将字符串分割转化成mac地址；
int str(char *s,unsigned char *mac)
{
	int i=0;
	char p1[6][3];
 	char flag[20],*p;
	memset(mac,0,6);
	
	if(strstr(s,"-")){
		p=strtok(s,"-");
		strcpy(flag,"-");
	}
	else if(strstr(s,":")){
		p=strtok(s,":");  
		strcpy(flag,":");
	}	
	else   goto err;								//对字符串进行分割得到mac字符串；
	
	while(p != NULL)
	{
		strcpy(p1[i],p);
		p= strtok(NULL, flag); 				// 此后每次调用，均使用 NULL 代替。
		mac[i]=htoi(p1[i]);
		if(mac[i]==-1)
			goto err;
		i++;
	}
	return 0;
	
err:
	printf("你输入的格式有问题\n");
	return -1;
}

int main(int argc, char* argv[])
{
	unsigned char mac[6];
	unsigned char hmac[6];
	memset(mac, 0, 6);
	memset(hmac, 0, 6);
	if (argc == 3) {
			int flag=str(argv[2],hmac); 
			if(flag==-1)
				return -1;												   //mac地址格式错误时候就退出;
		if (strcmp(argv[1],"all")==0){                                    //写入全部的mac地址
			for(int i=0;i<=1;i++){
			nhx_set_mac(i*6,hmac, 6);
			nhx_get_mac(i*6,mac, 6);
			printf("eth%d=%02X:%02X:%02X:%02X:%02X:%02X\n",i,mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]); 
			mac_add(hmac);
			}
		}
	else if(strstr(argv[1],"eth")){  									//写入单个的mac地址
			char *p=strtok(argv[1],"eth");
			unsigned int i=atoi(p);   
			if(i>=0&&i<=5){
			nhx_set_mac(i*6,hmac, 6);
			nhx_get_mac(i*6,mac, 6);
			printf("eth%d=%02X:%02X:%02X:%02X:%02X:%02X\n",i,mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]); 
			}
			else{
				printf("error\r\n");
			}
		}
		else{
			printf("error\r\n");
		}		
		
	}else if (argc == 2){ 
		 if(strcmp(argv[1],"all")==0){											//输出全部的mac地址
			 for(int i=0;i<=1;i++){
				nhx_get_mac(i*6,mac, 6);
				printf("eth%d=%02X:%02X:%02X:%02X:%02X:%02X\n",i,mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);   //输出全部的mac地址
			 } 
		}else if(strstr(argv[1],"eth"))  										//输出单个的mac地址
		{   
			char *p=strtok(argv[1],"eth");
			unsigned int i=atoi(p);
			if(i>=0&&i<=5){
			nhx_get_mac(i*6,mac, 6);
			printf("%02X:%02X:%02X:%02X:%02X:%02X\n",mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);  //检索是否含有eth，读取其中的数字，并输出相应的mac地址；
			}
			else {
				 printf("error\r\n");
			}
		}
		else if(strstr(argv[1],"ath0")){	                     
			nhx_get_mac(0,mac, 6);
			for(int j=0;j<=1;j++)
				mac_add(mac);
			printf("%02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]); 
		   }
		else if(strstr(argv[1],"ath1")){
			nhx_get_mac(0,mac, 6);
			for(int j=0;j<=2;j++)
				mac_add(mac);
			printf("%02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]); 
		}
	}else{
		nhx_get_mac(0,mac, 6);
		printf("%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	}
	return 0;
}
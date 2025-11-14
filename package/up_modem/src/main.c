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
#include <curl/curl.h>
#include <pthread.h>

void deleteLastCharacter(char *str) {
   int len = strlen(str);
   if(len > 0) {
      str[len-1] = '\0';
   }
}

char *order(char* order)                     //使用linux命令并返回结果值
{
	FILE * fp;
	char *s;
	char *buffer;
	s = (char *)malloc(255);
    buffer = (char *)malloc(255);
	memset(buffer,0,255);
    fp=popen(order,"r");
    while( fgets(s,sizeof(s),fp) !=NULL)
		strcat(buffer,s);
    pclose(fp);
	buffer[strlen(buffer) - 1] = '\0';
	return buffer;
}
 
void* thread_function(void* arg) {
    
	char pa_size[128];
	char *str;
	char *str1;
	strcpy(pa_size,(char *) arg);
	str=order(pa_size);
	printf("下载文件大小为%s\n",str);
	
	deleteLastCharacter(str);
	
	while(1)
	{
		str1=order(" du -h /tmp/04.tar.gz | awk   '{print $1}'");
		printf("%s\n",str1);
		
		deleteLastCharacter(str1);	
		
		int a1=atoi(str1);
		int a=atoi(str);
		
		printf("test:%d%\nd\n",a1,a);
		
		
		float a=(a1/a)*100;
		
		printf("已下载%f %% \n",a);
		
		sleep(1);
	}
 
/*     int* result = malloc(sizeof(int));
    *result = thread_id * 2; */
 
    //printf("Thread %d finished\n", thread_id);
    pthread_exit(0); // 退出并返回结果
}


int main(int argc, char* argv[])
{
	char find[28];
	char buffer[128];
	char pa_size[128];
	char download[256];
	char md5sum[256];
	char *key;
	const char user_ip[50]="ubuntu@43.136.19.43";
	const char password[50]="Slkyun123456";
	const char path[50]="/home/ubuntu/modem";
	const char dw_path[50]="/home/ubuntu/modem/04.tar.gz";
	
	
	sprintf(find,"sshpass -p '%s' ssh %s sudo find -name 04.tar.gz",password,user_ip);
	sprintf(buffer,"sshpass -p '%s' ssh %s ls %s",password,user_ip,path);
	sprintf(download,"sshpass -p '%s' scp %s:%s -P /tmp/",password,user_ip,dw_path);
	sprintf(md5sum,"sshpass -p '%s' ssh %s md5sum %s | awk   '{print $1}' ",password,user_ip,dw_path);
	sprintf(pa_size,"sshpass -p '%s' ssh %s du -h %s | awk   '{print $1}' ",password,user_ip,dw_path);
	//du -h 04.tar.gz | awk   '{print $1}'
	//sshpass -p 'Slkyun123456' ssh ubuntu@43.136.19.43 du -h /home/ubuntu/modem/04.tar.gz | awk '{print $1}'
	
	
	char *str;
	str=order(find);
	int len=strlen(str);
	if( len != 0 )
	{
		str=order(buffer);
		printf("%s\n",str);	
		
		key=order(md5sum);
		printf("%s\n",key);	
		
		pthread_t thread;
		//int thread_id = 1;
	 
		// 创建线程
		if (pthread_create(&thread, NULL, thread_function, pa_size) != 0) {
			fprintf(stderr, "Failed to create thread\n");
			return 1;
		}
		
		str=order(download);
		printf("%s\n",str);	
		
/* 		void* result;
		// 等待子线程结束并获取结果
		if (pthread_join(thread, &result) != 0) {
			fprintf(stderr, "Failed to join thread\n");
			return 1;
		}
	 
		printf("Child thread returned: %d\n", *(int*)result);
		free(result); // 释放结果内存 */
	 

		str=order("md5sum /tmp/04.tar.gz | awk '{print $1}'");
		
		if( strcmp(key,str) == 0 )
		{
			printf("下载升级包成功\n");
			printf("开始解压升级包\n");
			system("tar -xzvf /tmp/04.tar.gz");			
		}
		else
			printf("下载文件失败\n");
		
	}
	else
		printf("模块已是最新版本\n");
		
	
    return 0;
}
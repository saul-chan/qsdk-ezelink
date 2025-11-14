#include <iostream>
#include <event2/event.h>
#include <event2/listener.h>
#include <event2/bufferevent.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#define MAXBUFLEN 1024
 
void do_accept(evutil_socket_t fd, short event, void *arg);
void do_read(evutil_socket_t fd, short event, void *arg);
void do_write(evutil_socket_t fd, short event, void *arg);
 
typedef struct _client 
{
    char buf[MAXBUFLEN];
    //已经写到的位置
    int n_written;
    //需要写到的位置
    int n_write_to;
    //存储偏移量
    int pos;
    //读事件
    struct event * read_event;
    //写事件
    struct event * write_event;
}client;
 
client * alloc_client(struct event_base * base,int fd)
{
    client *cli = (client *)malloc(sizeof(client));
    cli->pos = cli->n_written = cli->n_write_to = 0;
    cli->read_event = event_new(base, fd, EV_READ | EV_PERSIST, do_read, cli);
    cli->write_event = event_new(base, fd, EV_WRITE | EV_PERSIST, do_write, cli);
    return cli;
}
 
void free_client(client * cli)
{
    //event_free内部将会调用event_del从Reactor中取消注册相关事件
    event_free(cli->read_event);
    event_free(cli->write_event);
    free(cli);
}
 
void do_write(evutil_socket_t fd, short events, void *arg)
{
    printf("write back to client.\n");
    ssize_t len;
    client *cli = (client *)arg;
 
    while(cli->n_written < cli->n_write_to)
    {
        len = send(fd, cli->buf + cli->n_written, cli->n_write_to - cli->n_written, 0);
        if(len < 0)
        {
            if(errno == EAGAIN)
                return;
            close(fd);
            free_client(cli);
        }
        cli->n_written += len;
    }
 
    if(cli->n_written == cli->pos)
        cli->n_write_to = cli->pos = cli->n_written = 0;
    event_del(cli->write_event);
}
void do_read(evutil_socket_t fd, short events, void *arg)
{
    char buf[MAXBUFLEN] = {0};
    ssize_t result = 0;
    int i = 0;
    client * cli = (client *)arg;
    while(1)
    {
        result = recv(fd, buf, MAXBUFLEN, 0);
        if(result <= 0)
            break;
        printf("get something\n");
        for(i = 0; i < result; i++)
        {
            cli->buf[cli->pos++] = buf[i];
            if(buf[i] == '\n')
            {
                cli->n_write_to = cli->pos;
                event_add(cli->write_event, NULL);
            }
        }
    }
 
    if(result == 0) //对端已关闭连接
    {
        printf("连接已关闭\n");
        close(fd);
        free_client(cli);
    }
    else if(result <0)
    {
        if(errno == EAGAIN)
            return;
        perror("recv");
        close(fd);
        free_client(cli);
    }
}
void do_accept(evutil_socket_t fd, short events, void *arg)
{
    printf("get a new connection.\n");
    struct event_base* base = (struct event_base *)arg;
 
    struct sockaddr_storage client_addr;
    socklen_t len = 0;
    int cli_fd = 0;
 
    if((cli_fd = accept(fd, (struct sockaddr *)&client_addr, &len)) < 0)
    {
        perror("accept");
        return;
    }
 
    evutil_make_socket_nonblocking(cli_fd);
 
    //建立新连接成功，将该句柄加入事件循环
    client * cli = alloc_client(base, cli_fd);
    event_add(cli->read_event, NULL);
}
 
int main(int argc, char **argv)
{
    struct sockaddr_in serv;
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = INADDR_ANY;
    serv.sin_port = htons(9211);
 
    int fd = socket(PF_INET, SOCK_STREAM, 0);
    if(fd < 0)
    {
        perror("socket");
        return -1;
    }
 
    int res;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &res, sizeof(res));
    //将监听socket设置为非阻塞
    evutil_make_socket_nonblocking(fd);
 
    if(bind(fd, (struct sockaddr *)&serv, sizeof(serv)) < 0)
    {
        perror("bind");
        return -1;
    }
 
    if(listen(fd, 5) < 0)
    {
        perror("listen");
        return -1;
    }
 
    //创建一个Reactor
    struct event_base *  base = event_base_new();
    //为监听句柄创建一个持久化的可读事件, 回调函数为do_accept，当fd可读时，将会调用do_accept
    struct event * listen_event = event_new(base, fd, EV_READ | EV_PERSIST, do_accept, (void *)base);
    //将事件处理器注册到事件循环
    event_add(listen_event, NULL);
    //开始事件循环
    event_base_dispatch(base);
    //释放Reactor
    event_base_free(base);
}
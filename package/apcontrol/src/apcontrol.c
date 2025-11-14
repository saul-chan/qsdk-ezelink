#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <syslog.h>
#include <fcntl.h>

#define PID_FILE_NAME "/tmp/run/apcontrol.pid"

int custom_sleep(int last_status);

int main(int argc, char* argv[])
{
    pid_t process_id = 0;
    pid_t sid = 0;
    // Create child process
    process_id = fork();
    // Indication of fork() failure
    if (process_id < 0)
    {
        printf("fork failed!\n");
        // Return failure in exit status
        exit(1);
    }
    // PARENT PROCESS. Need to kill it.
    if (process_id > 0)
    {
        printf("daemon creatd with process id %d \n", process_id);
        // return success in exit status
        exit(0);
    }

    int pidFilehandle;
    pidFilehandle = open(PID_FILE_NAME, O_RDWR|O_CREAT, 0600);
    if (pidFilehandle == -1 )
    {
        /* Couldn't open lock file */
        openlog("slog", LOG_PID|LOG_CONS, LOG_USER);
        syslog(LOG_INFO, "Could not open PID lock file %s, exiting", PID_FILE_NAME);
        closelog();
        exit(EXIT_FAILURE);
    }
    char str[10];
    sprintf(str,"%d\n",getpid());
    write(pidFilehandle, str, strlen(str));

    //unmask the file mode
    fprintf(stderr, "Unmask\n");
    umask(0);
    //set new session
    sid = setsid();
    if(sid < 0)
    {
        // Return failure
        fprintf(stderr, "Return error\n");
        exit(1);
    }
    // Change the current working directory to root.
    chdir("/");
    // Close stdin. stdout and stderr
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);

    // Open a log file in write mode.
    while (1)
    {
        fprintf(stderr, "Loggin info \n");
        int status = system("/bin/hook.sh");
        //int status = system("echo 'ok'");
        if (status != 0) {
            openlog("slog", LOG_PID|LOG_CONS, LOG_USER);
            //syslog(LOG_ERR, "executing hook returned error from apcontrol");
            closelog();
        }
        custom_sleep(status);
    }
    return (0);
}

int custom_sleep(int last_status)
{
    //system("/sbin/uci get ezelink.updater.updateInterval");
    //system("cat /tmp/updater");
    int sleepInterval = 120;
    FILE *fp;
    fp = popen("/sbin/uci get ezelink.updater.updateInterval", "r");
    //fp = popen("cat /tmp/updater", "r");
    if (fp == NULL) {
        openlog("slog", LOG_PID|LOG_CONS, LOG_USER);
        syslog(LOG_ERR, "Error reading interval value from config in apcontrol");
        closelog();
    }
    char chInt[10];
    while (fgets(chInt, sizeof(chInt)-1, fp) != NULL) {
        int sec = atoi(chInt);
        if (sec > 0) {
            sleepInterval = sec;
        }
    }
    pclose(fp);
    if (last_status != 0 && sleepInterval > 30) {
        sleepInterval = 30;
    }
    sleep(sleepInterval);
    return 0;
}

 /**
 * @file bkgfork.hpp
 * @brief functions to fork into background
 * @author Alex Ivanov
 */

#pragma once
#include "types.h"
#include <functional>

#include <cstdlib>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>         //daemon
#include <time.h>           //get time
#include <string.h>

#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <iostream>

typedef std::function<void (int)> BkgSignalHandler;
using std::cout;
using std::cerr;

//------------------------------------------------------------------------------
//
int pidFilehandle_;
BkgSignalHandler SignalHandler_;

void ServiceShutdown()
{
    close(pidFilehandle_);
}

void signal_handler(int sig)
{
    switch(sig)
    {
        case SIGINT:
        case SIGTERM:
            SignalHandler_(sig);
            ServiceShutdown();
            exit(EXIT_SUCCESS);
            break;
        default:
            break;
    }
}


void bkgfork(const char *rundir, const char *pidfile, BkgSignalHandler handler)
{
    int pid, sid, i;
    char str[10];
    struct sigaction newSigAction;
    sigset_t newSigSet;
    
    SignalHandler_ = handler;
    
    /* Check if parent process id is set */
    if (getppid() == 1)
    {
        /* PPID exists, therefore we are already a daemon */
        return;
    }

    /* Set signal mask - signals we want to block */
    sigemptyset(&newSigSet);
    sigaddset(&newSigSet, SIGCHLD);  /* ignore child - i.e. we don't need to wait for it */
    sigaddset(&newSigSet, SIGTSTP);  /* ignore Tty stop signals */
    sigaddset(&newSigSet, SIGTTOU);  /* ignore Tty background writes */
    sigaddset(&newSigSet, SIGTTIN);  /* ignore Tty background reads */
    sigprocmask(SIG_BLOCK, &newSigSet, NULL);   /* Block the above specified signals */
    
    /* Set up a signal handler */
    newSigAction.sa_handler = signal_handler;
    sigemptyset(&newSigAction.sa_mask);
    newSigAction.sa_flags = 0;
    
    /* Signals to handle */
    sigaction(SIGHUP, &newSigAction, NULL);     /* catch hangup signal */
    sigaction(SIGTERM, &newSigAction, NULL);    /* catch term signal */
    sigaction(SIGINT, &newSigAction, NULL);     /* catch interrupt signal */
    //sigaction(SIGUSR1, &newSigAction, NULL);    /* catch interrupt signal */
    
    /* Fork*/
    pid = fork();
    if (pid < 0)
    {
        /* Could not fork */
        cout <<"can't fork, exiting\n";
        exit(EXIT_FAILURE);
    }
    
    if (pid > 0)
    {
        /* Child created ok, so exit parent process */
        cout <<"daemon process created: " << pid << "\n";
        exit(EXIT_SUCCESS);
    }
    
    /* Child continues */ 
    umask(027); /* Set file permissions 750 */
    
    /* Get a new process group */
    sid = setsid();
    if (sid < 0)
    {
        exit(EXIT_FAILURE);
    }
    
    /* close all descriptors */
    for (i = getdtablesize(); i >= 0; --i)
    {
        close(i);
    }
    
    /* Route I/O connections */

    /* Open STDIN */
    i = open("/dev/null", O_RDWR);
    /* STDOUT */
    dup(i);
    /* STDERR */
    dup(i);
    chdir(rundir); /* change running directory */
    
    /* Ensure only one copy */
    pidFilehandle_ = open(pidfile, O_RDWR|O_CREAT, 0600); 
    if (pidFilehandle_ == -1 )
    {
        /* Couldn't open lock file */
        //ERROR << "Could not open PID lock file " << pidfile << ", exiting\n";
        exit(EXIT_FAILURE);
    }
    
    /* Try to lock file */
    if (lockf(pidFilehandle_,F_TLOCK,0) == -1)
    {
        /* Couldn't get lock on lock file */
        //ERROR <<"Could not lock PID lock file " << pidfile << ", exiting\n";
        exit(EXIT_FAILURE);
    }

    /* Get and format PID */
    sprintf(str,"%d\n",getpid());
    /* write pid to lockfile */
    write(pidFilehandle_, str, strlen(str));
}

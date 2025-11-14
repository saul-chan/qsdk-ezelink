#include <stdio.h>
#include <getopt.h>
#include <string.h>

#include "global_def.h"
#include "utils.h"
#include "action.h"
#include "eigencomm_devices_list.h"

#define BTOOL_VERSION "V1.0.0"

static fibo_usbdev_t *pdev = NULL;

// command line options
static const struct option options[] = {{ "port",       required_argument,  NULL, 'p' },
                                        { "cfgfile",    required_argument,  NULL, 'c' },
                                        { "single_burn",required_argument,  NULL, 'b' },
                                        { "burnlist",   required_argument,  NULL, 'B' },
                                        { "single_erase", required_argument,  NULL, 'e' },
                                        { "eraselist",  required_argument,  NULL, 'E' },
                                        { "file",       required_argument,  NULL, 'f' },
                                        { "readmem",    required_argument,  NULL, 'R' },
                                        { "split",      no_argument,        NULL, 'S' },
                                        { "reset",      no_argument,        NULL, 'r' },
                                        { "skip",       no_argument,        NULL, 's' },
                                        { "version",    no_argument,        NULL, 'v' },
                                        { "help",       no_argument,        NULL, 'h' }};

static const char *opt_string = "p:c:f:b:B:e:E:R:Srsvh"; // ':'means has a parameter,for exp: "p:" means -p param, "v" means -v

// action table
typedef int32_t(*ActionHandleFuncP)(stPrimCliCfg* actionCfg);
typedef struct {
    const char *actionName;
    const ActionHandleFuncP actionFunc;
}stAction;

static const stAction actions[] = {
    { "split", action_split_pkg },
    { "eraselist", action_erase_list },
    { "burnlist", action_burn_list },
    { "single_burn", action_burn },
    { "single_erase", action_erase },
    { "readmem", action_read_memory},
};

static void print_help() {
  // clang-format off
  fprintf(stdout, "upgrade_tool is a tool to burn image files\n\n"
          "USAGE:\n"
          "    upgrade_tool [options] <command> [<arguments...>]\n\n"
          "VERSION:\n"
          "    %s\n\n"
          "OPTIONS:\n"
          "    -p, --port              Set uart or usb port\n"
          "    -c, --cfgfile           Set configuretion file path\n"
          "    -b, --single_burn       Burn image,params: [BL|AP|CP|FF|OTHER1|OTHER2|OTHER3|OTHER4|OTHER5]\n"
          "    -B, --burnlist          Burn image list, params: [BL|AP|CP|FF] [BL|AP|CP|FF] [BL|AP|CP|FF|..]...\n"
          "    -e, --single_erase      Erase specified section: [addr] [length] [type]\n"
          "    -E, --eraselist         Erase flash type list, params: [all|nvm|cal] [all|nvm|cal] [all|nvm|cal]\n"
          "    -f, --file              Set burn image binpkg file\n"
          "    -R, --readmem,          Read memory from UE, params: [addr] [length] [path]\n"
          "    -S, --split             Split pkg file\n"
          "    -r, --reset             System reset after burn\n"
          "    -s, --skip              Skip agent boot download\n"
          "    -v, --version           Print tool version\n"
          "    -h, --help              Print help information\n",
          BTOOL_VERSION
  );
  fflush(stdout);
  // clang-format on
}

fibo_usbdev_t *eigencomm_find_devices_in_table(int idvendor, int idproduct, int check_port_type)
{
        int i, size = 0;
    fibo_usbdev_t *pdev = NULL;

    // LogInfo("start\n");
    if (check_port_type) {
        size = sizeof(eigencomm_devices_table)/sizeof(eigencomm_devices_table[0]);
        for (i=0; i<size; i++)
        {
            pdev = &eigencomm_devices_table[i];

            if ((pdev->idVendor == idvendor) && (pdev->idProduct == idproduct)) {
                goto FIND;
            }
        }

        if (check_port_type == 1) {
            return NULL;
        }
    }

    size = sizeof(eigencomm_dl_devices_table)/sizeof(eigencomm_dl_devices_table[0]);
    for (i=0; i<size; i++)
    {
        pdev = &eigencomm_dl_devices_table[i];
        if ((pdev->idVendor == idvendor) && (pdev->idProduct == idproduct)) {
            goto FIND;
        }
    }

    return NULL;
FIND:
    pdev->ttyfd = -1;
    pdev->usbdev = -1;
    pdev->tcp_client_fd = -1;
    pdev->pcie_fd = -1;
    return pdev;
}

static int CheckDLPort(char *portname, char *syspath, int times)
{
    int i = 0;

    LogInfo("wait for dl port\r\n");
    for(i=0; i<times; i++) {
        pdev = fibo_get_fibocom_device(eigencomm_find_devices_in_table, portname, syspath, 0);
        if (pdev != NULL) {
            return 0;
        }

        usleep(5000);
    }
    return -1;
}


int32_t action_handle(stPrimCliCfg* actionCfg)
{
    int32_t ret = 0;
    int32_t i,act_len;
    ActionHandleFuncP pFunc = NULL;
    stPrimCliCfg* _pActCfg = actionCfg;
    printf("actionCfg is %s\r\n", actionCfg->action);
    // action
    act_len = sizeof(actions)/sizeof(stAction);
    for (i=0; i<act_len; i++)
    {
        lowercase(_pActCfg->action);
        if (strstr((const char*)_pActCfg->action, actions[i].actionName) != NULL)
        {
            pFunc = actions[i].actionFunc;
        }

        if (pFunc != NULL)
        {
            printf("supported action: %s\r\n", actions[i].actionName);
            ret = pFunc(_pActCfg);
        }

        pFunc = NULL;
    }
    printf("all supported action is end\r\n");
    return ret;
}


int popen_write(const char*cmd)
{
    printf("%s %d  cmd=%s\n", __func__, __LINE__,cmd);
    FILE *fp;
    //char buf[256] = {0};
    if((fp = popen(cmd, "r")) == NULL)
    {
        printf("Fail to popen\n");
        return -1;
    }
    pclose(fp);
    return 0;
}

int copy_image(char *imageFile)
{
    int ret=0;
    char cmd[256]={0};

    snprintf(cmd, sizeof(cmd), "rm %s/*.binpkg", PATH_PREFIX);
    popen_write(cmd);

    snprintf(cmd, sizeof(cmd), "rm %s/ap_bootloader.bin", PATH_PREFIX);
    popen_write(cmd);
    snprintf(cmd, sizeof(cmd), "rm %s/ap_fibo_soft.bin", PATH_PREFIX);
    popen_write(cmd);
    snprintf(cmd, sizeof(cmd), "rm %s/cp-demo-flash.bin", PATH_PREFIX);
    popen_write(cmd);

    sprintf(cmd,"cp %s %s/image.binpkg",imageFile, PATH_PREFIX);
    ret = popen_write(cmd);
    if(ret != 0)
    {
        printf("image file copy error\n");
        return -1;
    }
    return 0;
}

int32_t eigencomm_download_main(int32_t argc, char **argv)
{
    int32_t c, ret=0;
    stPrimCliCfg cliCfg;
    char imageFile[256]={0};
    char portname[MAX_PATH_LEN] = {0}, syspath[MAX_PATH_LEN] = {0};

    memset(&cliCfg, 0, sizeof(stPrimCliCfg));
    umask(0);
    optind = 1;//must set to 1
    while ((c = getopt_long(argc, argv, opt_string, options, NULL)) != -1)
    {
        switch(c) {
            case 'h':
                print_help();
                return 0;
            case 'v':
                printf("BTool version %s\n", BTOOL_VERSION);
                return 0;
            case 'p':
#if 0
                strncpy(cliCfg.port, optarg, sizeof(cliCfg.port));
                if(strstr(cliCfg.port, "ttyUSB") != NULL)
                    {
                    strncpy(cliCfg.cfgFile, "./config/cfg_ec718s_uart.ini", sizeof(cliCfg.cfgFile));
                    printf("cfg is cfg_ec618_uart.ini\n");
                    }
                else if(strstr(cliCfg.port, "ttyACM") != NULL)
                    {
                    strncpy(cliCfg.cfgFile, "./config/cfg_ec718p_usb.ini", sizeof(cliCfg.cfgFile));
                    printf("cfg is cfg_ec618_usb.ini\n");
                    }
#endif
                break;
            case 'c':
                strncpy(cliCfg.cfgFile, optarg, sizeof(cliCfg.cfgFile));
                break;
            case 'b':
                strncpy(cliCfg.burnFileType, optarg, sizeof(cliCfg.burnFileType));
                strncpy(cliCfg.action, "single_burn", sizeof(cliCfg.action));
                break;
            case 'B':
                strncpy(cliCfg.burnFileList, optarg, sizeof(cliCfg.burnFileList));
                strncpy(cliCfg.action, "burnlist", sizeof(cliCfg.action));
                break;
            case 'e':
                strncpy(cliCfg.eraseSection, optarg, sizeof(cliCfg.eraseSection));
                strncpy(cliCfg.action, "single_erase", sizeof(cliCfg.action));
                break;
            case 'E':
                strncpy(cliCfg.eraseList, optarg, sizeof(cliCfg.eraseList));
                strncpy(cliCfg.action, "eraselist", sizeof(cliCfg.action));
                break;
            case 'f':
                strncpy(imageFile, optarg, sizeof(imageFile));
                printf("imageFile is %s\r\n",imageFile);
                copy_image(imageFile);

                snprintf(cliCfg.cfgFile, sizeof(cliCfg.cfgFile), "%s%s", PATH_PREFIX, INI_718S_PATH);
                strncpy(cliCfg.eraseList, "ALL", sizeof(cliCfg.eraseList));
                strncpy(cliCfg.burnFileList, "BL AP CP", sizeof(cliCfg.burnFileList));
                strncpy(cliCfg.action, "split eraselist burnlist", sizeof(cliCfg.action));
                cliCfg.reset = 1;
                break;
            case 'R':
                strncpy(cliCfg.readSection, optarg, sizeof(cliCfg.readSection));
                strncpy(cliCfg.action, "readmem", sizeof(cliCfg.action));
                break;
            case 's':
                cliCfg.skipAgDl = 1;
                break;
            case 'r':
                cliCfg.reset = 1;
                break;
            case 'S':
                strncpy(cliCfg.action, "split", sizeof(cliCfg.action));
                break;
            default:
                print_help();
                return -1;
        }
    }

    if (CheckDLPort(portname, syspath, 60000)) {
        return -1;
    }
    strncpy(cliCfg.port, pdev->portname, sizeof(cliCfg.port));

    ret = action_handle(&cliCfg);

    return ret;
}

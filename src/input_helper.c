#define _GNU_SOURCE
#include <linux/uinput.h>
#include <linux/input-event-codes.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <math.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/prctl.h>

static int pads[8],system_fd=-1,system_enabled=0;
static double updated[8],system_updated;
static unsigned char keys[KEY_MAX+1];
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
static const char *value(const char *json,const char *key){
 char term[80];snprintf(term,sizeof(term),"\"%s\"",key);const char *scan=json,*match;
 while((match=strstr(scan,term))){const char *before=match;while(before>json&&(before[-1]==' '||before[-1]=='\t'||before[-1]=='\r'||before[-1]=='\n'))before--;const char *p=match+strlen(term);while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')p++;if(before>json&&(before[-1]=='{'||before[-1]==',')&&*p==':'){p++;while(*p==' '||*p=='\t')p++;return p;}scan=match+1;}return NULL;
}
static int string_value(const char*j,const char*k,char*out,size_t n){
 const char*p=value(j,k);if(!p||*p++!='"')return 0;size_t i=0;
 while(*p&&*p!='"'&&i+1<n){
  if(*p=='\\'){p++;if(*p=='n')out[i++]='\n';else if(*p=='t')out[i++]='\t';else if(*p=='"'||*p=='\\')out[i++]=*p;else return 0;p++;}
  else out[i++]=*p++;
 }out[i]=0;return *p=='"';
}
#include "deck_protocol.h"
static double number(const char*j,const char*k,double fallback){const char*p=value(j,k);if(!p)return fallback;char*end;double v=strtod(p,&end);return end==p||!isfinite(v)?fallback:v;}
static int boolean(const char*j,const char*k){const char*p=value(j,k);return p&&strncmp(p,"true",4)==0;}
static int array(const char*j,const char*k,double*out,int count){const char*p=value(j,k);if(!p||*p++!='[')return 0;for(int i=0;i<count;i++){char*end;out[i]=strtod(p,&end);if(end==p||!isfinite(out[i]))return 0;p=end;while(*p==' ')p++;if(i<count-1){if(*p++!=',')return 0;}else if(*p!=']')return 0;}return 1;}
static double bound(double x,double lo,double hi){return x<lo?lo:x>hi?hi:x;}
static void event(int fd,unsigned short type,unsigned short code,int value){if(fd<0)return;struct input_event e={0};e.type=type;e.code=code;e.value=value;(void)write(fd,&e,sizeof(e));}
static void sync_device(int fd){event(fd,EV_SYN,SYN_REPORT,0);}
static const unsigned short buttons[16]={BTN_SOUTH,BTN_EAST,BTN_WEST,BTN_NORTH,BTN_TL,BTN_TR,BTN_TL2,BTN_TR2,BTN_SELECT,BTN_START,BTN_THUMBL,BTN_THUMBR,BTN_DPAD_UP,BTN_DPAD_DOWN,BTN_DPAD_LEFT,BTN_DPAD_RIGHT};
static const unsigned short axes[4]={ABS_X,ABS_Y,ABS_RX,ABS_RY};
static int setup_axis(int fd,int code,int min,int max){struct uinput_abs_setup a={0};a.code=code;a.absinfo.minimum=min;a.absinfo.maximum=max;a.absinfo.flat=0;return ioctl(fd,UI_SET_ABSBIT,code)||ioctl(fd,UI_ABS_SETUP,&a);}
static const struct { const char *name; int code; } key_codes[] = {
 {"Delete", KEY_DELETE},
 {"Home", KEY_HOME},
 {"End", KEY_END},
 {"PageUp", KEY_PAGEUP},
 {"PageDown", KEY_PAGEDOWN},
 {"MetaLeft", KEY_LEFTMETA},
 {"MetaRight", KEY_RIGHTMETA},
 {"Backslash", KEY_BACKSLASH},
 {"CapsLock", KEY_CAPSLOCK},
 {"Numpad0", KEY_KP0},
 {"Numpad1", KEY_KP1},
 {"Numpad2", KEY_KP2},
 {"Numpad3", KEY_KP3},
 {"Numpad4", KEY_KP4},
 {"Numpad5", KEY_KP5},
 {"Numpad6", KEY_KP6},
 {"Numpad7", KEY_KP7},
 {"Numpad8", KEY_KP8},
 {"Numpad9", KEY_KP9},
 {"NumpadDecimal", KEY_KPDOT},
 {"NumpadMultiply", KEY_KPASTERISK},
 {"NumpadAdd", KEY_KPPLUS},
 {"NumpadSubtract", KEY_KPMINUS},
 {"NumpadDivide", KEY_KPSLASH},
 {"NumpadEnter", KEY_KPENTER},
 {"NumpadEqual", KEY_KPEQUAL},
 {"NumLock", KEY_NUMLOCK},
 {"Space", KEY_SPACE},
 {"Enter", KEY_ENTER},
 {"Escape", KEY_ESC},
 {"Tab", KEY_TAB},
 {"Backspace", KEY_BACKSPACE},
 {"ArrowLeft", KEY_LEFT},
 {"ArrowRight", KEY_RIGHT},
 {"ArrowUp", KEY_UP},
 {"ArrowDown", KEY_DOWN},
 {"ShiftLeft", KEY_LEFTSHIFT},
 {"ShiftRight", KEY_RIGHTSHIFT},
 {"ControlLeft", KEY_LEFTCTRL},
 {"ControlRight", KEY_RIGHTCTRL},
 {"AltLeft", KEY_LEFTALT},
 {"AltRight", KEY_RIGHTALT},
 {"Minus", KEY_MINUS},
 {"Equal", KEY_EQUAL},
 {"BracketLeft", KEY_LEFTBRACE},
 {"BracketRight", KEY_RIGHTBRACE},
 {"Semicolon", KEY_SEMICOLON},
 {"Quote", KEY_APOSTROPHE},
 {"Comma", KEY_COMMA},
 {"Period", KEY_DOT},
 {"Slash", KEY_SLASH},
 {"Backquote", KEY_GRAVE},
 {"MediaPlayPause", KEY_PLAYPAUSE},
 {"MediaNext", KEY_NEXTSONG},
 {"MediaPrevious", KEY_PREVIOUSSONG},
 {"VolumeUp", KEY_VOLUMEUP},
 {"VolumeDown", KEY_VOLUMEDOWN},
 {"VolumeMute", KEY_MUTE},
 {"KeyA", KEY_A},
 {"KeyB", KEY_B},
 {"KeyC", KEY_C},
 {"KeyD", KEY_D},
 {"KeyE", KEY_E},
 {"KeyF", KEY_F},
 {"KeyG", KEY_G},
 {"KeyH", KEY_H},
 {"KeyI", KEY_I},
 {"KeyJ", KEY_J},
 {"KeyK", KEY_K},
 {"KeyL", KEY_L},
 {"KeyM", KEY_M},
 {"KeyN", KEY_N},
 {"KeyO", KEY_O},
 {"KeyP", KEY_P},
 {"KeyQ", KEY_Q},
 {"KeyR", KEY_R},
 {"KeyS", KEY_S},
 {"KeyT", KEY_T},
 {"KeyU", KEY_U},
 {"KeyV", KEY_V},
 {"KeyW", KEY_W},
 {"KeyX", KEY_X},
 {"KeyY", KEY_Y},
 {"KeyZ", KEY_Z},
 {"Digit0", KEY_0},
 {"Digit1", KEY_1},
 {"Digit2", KEY_2},
 {"Digit3", KEY_3},
 {"Digit4", KEY_4},
 {"Digit5", KEY_5},
 {"Digit6", KEY_6},
 {"Digit7", KEY_7},
 {"Digit8", KEY_8},
 {"Digit9", KEY_9},
 {"F1", KEY_F1},
 {"F2", KEY_F2},
 {"F3", KEY_F3},
 {"F4", KEY_F4},
 {"F5", KEY_F5},
 {"F6", KEY_F6},
 {"F7", KEY_F7},
 {"F8", KEY_F8},
 {"F9", KEY_F9},
 {"F10", KEY_F10},
 {"F11", KEY_F11},
 {"F12", KEY_F12},
        {"F13", KEY_F13},
        {"F14", KEY_F14},
        {"F15", KEY_F15},
        {"F16", KEY_F16},
        {"F17", KEY_F17},
        {"F18", KEY_F18},
        {"F19", KEY_F19},
        {"F20", KEY_F20},
        {"F21", KEY_F21},
        {"F22", KEY_F22},
        {"F23", KEY_F23},
        {"F24", KEY_F24},
 {"Shift", KEY_LEFTSHIFT},
 {"Control", KEY_LEFTCTRL},
 {"Alt", KEY_LEFTALT},
};
static int keycode(const char *s) {
 for (unsigned i = 0; i < sizeof(key_codes)/sizeof(key_codes[0]); i++)
  if (!strcmp(s, key_codes[i].name)) return key_codes[i].code;
 return -1;
}
static int create_device(int player,int system){int fd=open("/dev/uinput",O_WRONLY|O_NONBLOCK|O_CLOEXEC);if(fd<0){printf("{\"type\":\"error\",\"code\":\"uinput_permission\",\"errno\":%d,\"message\":\"Grant this user access to /dev/uinput using the documented udev group rule. Do not run the network service as root.\"}\n",errno);fflush(stdout);return -1;}
 ioctl(fd,UI_SET_EVBIT,EV_KEY);ioctl(fd,UI_SET_EVBIT,EV_SYN);
 if(system){ioctl(fd,UI_SET_KEYBIT,KEY_LEFTMETA);for(unsigned k=0;k<sizeof(key_codes)/sizeof(key_codes[0]);k++)ioctl(fd,UI_SET_KEYBIT,key_codes[k].code);ioctl(fd,UI_SET_KEYBIT,BTN_LEFT);ioctl(fd,UI_SET_KEYBIT,BTN_RIGHT);ioctl(fd,UI_SET_KEYBIT,BTN_MIDDLE);ioctl(fd,UI_SET_EVBIT,EV_REL);ioctl(fd,UI_SET_RELBIT,REL_X);ioctl(fd,UI_SET_RELBIT,REL_Y);ioctl(fd,UI_SET_RELBIT,REL_WHEEL);ioctl(fd,UI_SET_RELBIT,REL_HWHEEL);}
 else{ioctl(fd,UI_SET_EVBIT,EV_ABS);for(int i=0;i<12;i++)ioctl(fd,UI_SET_KEYBIT,buttons[i]);for(int i=0;i<4;i++)if(setup_axis(fd,axes[i],-32767,32767))goto fail;if(setup_axis(fd,ABS_Z,0,255)||setup_axis(fd,ABS_RZ,0,255)||setup_axis(fd,ABS_HAT0X,-1,1)||setup_axis(fd,ABS_HAT0Y,-1,1))goto fail;}
 struct uinput_setup setup={0};setup.id.bustype=BUS_VIRTUAL;setup.id.vendor=0;setup.id.product=system?2:1;setup.id.version=1;snprintf(setup.name,sizeof(setup.name),system?"Controller+ System Controls":"Controller+ Gamepad %d",player+1);
 if(ioctl(fd,UI_DEV_SETUP,&setup)<0||ioctl(fd,UI_DEV_CREATE)<0)goto fail;return fd;
 fail:close(fd);puts("{\"type\":\"error\",\"code\":\"uinput_create_failed\"}");fflush(stdout);return -1;
}
static void neutral(int player){if(pads[player]<0)return;for(int i=0;i<12;i++)event(pads[player],EV_KEY,buttons[i],0);for(int i=0;i<4;i++)event(pads[player],EV_ABS,axes[i],0);event(pads[player],EV_ABS,ABS_Z,0);event(pads[player],EV_ABS,ABS_RZ,0);event(pads[player],EV_ABS,ABS_HAT0X,0);event(pads[player],EV_ABS,ABS_HAT0Y,0);sync_device(pads[player]);updated[player]=0;}
static void release_system(const char *reason){for(int i=0;i<=KEY_MAX;i++)if(keys[i]){event(system_fd,EV_KEY,i,0);keys[i]=0;}sync_device(system_fd);printf("{\"type\":\"system-reset\",\"enabled\":%s,\"reason\":\"%s\"}\n",system_enabled?"true":"false",reason);fflush(stdout);}
/* No shell: bounded subprocesses for optional X11 tools. Children are always reaped. */
static int command(const char *const argv[], char *output, size_t capacity, double timeout) {
 int fds[2]; if(pipe2(fds,O_CLOEXEC)<0)return 0;
 pid_t parent=getpid(),child=fork();
 if(child==0){prctl(PR_SET_PDEATHSIG,SIGKILL);if(getppid()!=parent)_exit(1);dup2(fds[1],STDOUT_FILENO);int null=open("/dev/null",O_RDWR);if(null>=0){dup2(null,STDIN_FILENO);dup2(null,STDERR_FILENO);close(null);}close(fds[0]);close(fds[1]);
  const char *tools=getenv("CONTROLLER_PLUS_LINUX_TOOLS_DIR");
  if(tools&&*tools&&(!strcmp(argv[0],"xdotool")||!strcmp(argv[0],"xprop"))){
   char executable[4096],libraries[4096];
   if(snprintf(executable,sizeof(executable),"%s/%s",tools,argv[0])>=(int)sizeof(executable)||snprintf(libraries,sizeof(libraries),"%s/lib",tools)>=(int)sizeof(libraries))_exit(127);
   setenv("LD_LIBRARY_PATH",libraries,1);execv(executable,(char *const *)argv);_exit(127);
  }
  execvp(argv[0],(char *const *)argv);_exit(127);}
 close(fds[1]);if(child<0){close(fds[0]);return 0;}
 fcntl(fds[0],F_SETFL,O_NONBLOCK);size_t used=0;double deadline=now()+timeout;int status=0,finished=0;
 while(now()<deadline){char chunk[1024];ssize_t n=read(fds[0],chunk,sizeof(chunk));if(n>0&&output&&capacity>1){size_t take=(size_t)n<capacity-used-1?(size_t)n:capacity-used-1;memcpy(output+used,chunk,take);used+=take;}
  if(waitpid(child,&status,WNOHANG)==child){finished=1;break;}struct pollfd fd={fds[0],POLLIN,0};poll(&fd,1,5);
 }
 if(!finished){kill(child,SIGKILL);while(waitpid(child,&status,0)<0&&errno==EINTR){}}
 if(finished&&output&&capacity>1){ssize_t n;while(used<capacity-1&&(n=read(fds[0],output+used,capacity-used-1))>0)used+=(size_t)n;}
 if(output&&capacity)output[used]=0;close(fds[0]);return finished&&WIFEXITED(status)&&WEXITSTATUS(status)==0;
}
static int front_supported=-1,front_enabled=0;
static double front_checked;
static char front_previous[256];
static void front_app(int force){
 if(!force&&now()-front_checked<.5)return;front_checked=now();
 char root[1024],props[4096],window[32],name[256]="";
 const char *display=getenv("DISPLAY");
 if(!display||!*display)goto unsupported;
 const char *root_args[]={"xprop","-root","_NET_ACTIVE_WINDOW",NULL};
 if(!command(root_args,root,sizeof(root),.2))goto unsupported;
 const char *hex=strstr(root,"0x");if(!hex)goto unsupported;
 size_t count=strspn(hex+2,"0123456789abcdefABCDEF");if(!count||count>16)goto unsupported;
 memcpy(window,hex,count+2);window[count+2]=0;
 if(strcmp(window,"0x0")){
  const char *args[]={"xprop","-id",window,"WM_CLASS",NULL};
  if(!command(args,props,sizeof(props),.2))goto unsupported;
  // ICCCM WM_CLASS is instance, class. Follow the class (the last quoted string).
  const char *scan=props;while((scan=strchr(scan,'"'))){const char *end=strchr(++scan,'"');if(!end)break;size_t n=(size_t)(end-scan);if(n<sizeof(name)){memcpy(name,scan,n);name[n]=0;}scan=end+1;}
 }
 if(force||front_supported!=1||strcmp(name,front_previous)){
  snprintf(front_previous,sizeof(front_previous),"%s",name);printf("{\"type\":\"front-app\",\"id\":");deck_json_string(name);printf(",\"name\":");deck_json_string(name);puts("}");fflush(stdout);
 }front_supported=1;return;
 unsupported:if(force||front_supported!=0){puts("{\"type\":\"front-app\",\"supported\":false}");fflush(stdout);}front_supported=0;
}
static void owner_hotkey(const char *json){
 char names[8][32];int n=deck_hotkey_names(json,names),codes[8],count=0,main=-1,normal=0;unsigned char previous[8];
 if(!n)return;
 for(int i=0;i<n;i++){
  int code;if(!strcmp(names[i],"cmd")||!strcmp(names[i],"win"))code=KEY_LEFTMETA;
  else if(!strcmp(names[i],"ctrl"))code=KEY_LEFTCTRL;else if(!strcmp(names[i],"alt"))code=KEY_LEFTALT;else if(!strcmp(names[i],"shift"))code=KEY_LEFTSHIFT;else code=keycode(names[i]);
  if(code<0)return;
  int modifier=code==KEY_LEFTMETA||code==KEY_RIGHTMETA||code==KEY_LEFTCTRL||code==KEY_RIGHTCTRL||code==KEY_LEFTSHIFT||code==KEY_RIGHTSHIFT||code==KEY_LEFTALT||code==KEY_RIGHTALT;
  if(!modifier){main=code;normal++;}else{int duplicate=0;for(int j=0;j<count;j++)if(codes[j]==code)duplicate=1;if(!duplicate)codes[count++]=code;}
 }
 if(normal!=1)return;codes[count++]=main;
 for(int i=0;i<count;i++){previous[i]=keys[codes[i]];if(!previous[i]){event(system_fd,EV_KEY,codes[i],1);sync_device(system_fd);}}
 for(int i=count-1;i>=0;i--)if(!previous[i]){event(system_fd,EV_KEY,codes[i],0);sync_device(system_fd);}
}
static int type_text(const char *json){
 char text[4097];if(!string_value(json,"text",text,sizeof(text)))return 0;
 if(!*text)return 1;
 const char *display=getenv("DISPLAY");
 const char *args[]={"xdotool","type","--clearmodifiers","--delay","0","--",text,NULL};
 if(!display||!*display||!command(args,NULL,0,5)){puts("{\"type\":\"error\",\"code\":\"text_unavailable\",\"message\":\"Text requires X11 and xdotool.\"}");return 0;}return 1;
}
static void tap_key(int code,int edit){
 if(code<0||(!edit&&keys[code]))return;
 event(system_fd,EV_KEY,code,keys[code]?2:1);sync_device(system_fd);
 if(!keys[code]){event(system_fd,EV_KEY,code,0);sync_device(system_fd);}
}
static void probe(void){
 const char *args[]={"xdotool","--version",NULL};
 int available=access("/dev/uinput",W_OK)==0;
 printf("{\"type\":\"capabilities\",\"os\":\"Linux\",\"gamepadBackend\":\"uinput\",\"gamepadAvailable\":%s,\"systemAvailable\":%s,\"textInput\":%s,\"pointerMode\":\"relative\",\"systemEnabled\":%s,\"supportedKeys\":[",available?"true":"false",available?"true":"false",getenv("DISPLAY")&&command(args,NULL,0,.3)?"true":"false",system_enabled?"true":"false");
 for(unsigned i=0;i<sizeof(key_codes)/sizeof(key_codes[0]);i++)printf("%s\"%s\"",i?",":"",key_codes[i].name);
 puts("]}");
}
#include "deck_sound.h"
static void handle(const char*line){char type[32],action[32],key[32];if(!string_value(line,"type",type,sizeof(type)))return;int player=(int)bound(number(line,"player",0),0,7);
 if(!strcmp(type,"probe")){probe();}
 else if(!strcmp(type,"input")){double a[4],b[16];if(!array(line,"axes",a,4)||!array(line,"buttons",b,16))return;if(pads[player]<0){pads[player]=create_device(player,0);if(pads[player]>=0)printf("{\"type\":\"device\",\"player\":%d,\"backend\":\"uinput\",\"created\":true}\n",player);}if(pads[player]>=0){for(int i=0;i<12;i++)event(pads[player],EV_KEY,buttons[i],b[i]>.5);for(int i=0;i<4;i++)event(pads[player],EV_ABS,axes[i],(int)(bound(a[i],-1,1)*32767));event(pads[player],EV_ABS,ABS_Z,(int)(bound(b[6],0,1)*255));event(pads[player],EV_ABS,ABS_RZ,(int)(bound(b[7],0,1)*255));event(pads[player],EV_ABS,ABS_HAT0X,(b[15]>.5)-(b[14]>.5));event(pads[player],EV_ABS,ABS_HAT0Y,(b[13]>.5)-(b[12]>.5));sync_device(pads[player]);updated[player]=now();}}
 else if(!strcmp(type,"neutral"))neutral(player);
 else if(!strcmp(type,"remove")){neutral(player);if(pads[player]>=0){ioctl(pads[player],UI_DEV_DESTROY);close(pads[player]);pads[player]=-1;}}
 else if(!strcmp(type,"system-permission")){system_enabled=boolean(line,"enabled");system_updated=system_enabled?now():0;if(system_enabled&&system_fd<0)system_fd=create_device(0,1);system_enabled=system_enabled&&system_fd>=0;if(!system_enabled)release_system("permission");printf("{\"type\":\"system-permission\",\"enabled\":%s}\n",system_enabled?"true":"false");}
 else if(!strcmp(type,"sound"))sound_command(line);
 else if(!strcmp(type,"sound-stop"))sound_stop_command(line);
 else if(!strcmp(type,"front-app")){front_enabled=1;front_app(1);}
 else if(!strcmp(type,"system-heartbeat")&&system_enabled)system_updated=now();
 else if(!strcmp(type,"system")&&system_enabled&&string_value(line,"action",action,sizeof(action))){system_updated=now();
  if(!strcmp(action,"move")){event(system_fd,EV_REL,REL_X,(int)bound(number(line,"x",0),-200,200));event(system_fd,EV_REL,REL_Y,(int)bound(number(line,"y",0),-200,200));}
  else if(!strcmp(action,"scroll")){event(system_fd,EV_REL,REL_HWHEEL,(int)bound(number(line,"x",0),-50,50));event(system_fd,EV_REL,REL_WHEEL,(int)bound(number(line,"y",0),-50,50));}
  else if(!strcmp(action,"click")){int b=(int)bound(number(line,"button",0),0,2);int c=b==2?BTN_MIDDLE:b==1?BTN_RIGHT:BTN_LEFT;keys[c]=boolean(line,"down");event(system_fd,EV_KEY,c,keys[c]);}
  else if(!strcmp(action,"key")&&string_value(line,"key",key,sizeof(key))){int c=keycode(key);if(c>=0){keys[c]=boolean(line,"down");event(system_fd,EV_KEY,c,keys[c]);}}
  else if(!strcmp(action,"release"))release_system("release");
  else if(!strcmp(action,"hotkey"))owner_hotkey(line);
  else if(!strcmp(action,"text"))type_text(line);
  else if(!strcmp(action,"edit")){int count=(int)bound(number(line,"delete",0),0,64);for(int i=0;i<count;i++)tap_key(KEY_BACKSPACE,1);type_text(line);}
  else if(!strcmp(action,"tap")&&string_value(line,"key",key,sizeof(key)))tap_key(keycode(key),0);
  sync_device(system_fd);
 }
 // Acknowledge completion even after permission rejection; never wedge the pipe.
 if(!strcmp(type,"system")){double id=number(line,"typingId",0);if(id>0&&id<=9007199254740991.0&&floor(id)==id)printf("{\"type\":\"typing-ack\",\"typingId\":%.0f}\n",id);}
 fflush(stdout);
}
int main(int argc,char**argv){for(int i=0;i<8;i++)pads[i]=-1;
 if(argc>1&&!strcmp(argv[1],"--self-test")){double a[4];if(!array("{\"axes\":[-1,0,1,0.5]}","axes",a,4)||a[0]!=-1||a[3]!=.5||array("{\"axes\":[nan,0,0,0]}","axes",a,4))return 1;puts("{\"type\":\"self-test\",\"ok\":true}");return 0;}
 release_system("startup");handle("{\"type\":\"probe\"}");char buffer[16385];size_t used=0;int dropping=0;struct pollfd in={STDIN_FILENO,POLLIN,0};
 for(;;){int result=poll(&in,1,100);if(result<0){if(errno==EINTR)continue;break;}if(result>0&&(in.revents&(POLLIN|POLLHUP))){char chunk[2048];ssize_t n=read(0,chunk,sizeof(chunk));if(n<=0)break;for(ssize_t i=0;i<n;i++){if(chunk[i]=='\n'){if(!dropping){buffer[used]=0;handle(buffer);}used=0;dropping=0;}else if(used<16384&&!dropping)buffer[used++]=chunk[i];else dropping=1;}}sound_tick();if(front_enabled)front_app(0);for(int i=0;i<8;i++)if(updated[i]&&now()-updated[i]>1)neutral(i);if(system_updated&&now()-system_updated>1){release_system("watchdog");system_updated=0;}}
 sound_shutdown();release_system("shutdown");if(system_fd>=0){ioctl(system_fd,UI_DEV_DESTROY);close(system_fd);}for(int i=0;i<8;i++)if(pads[i]>=0){neutral(i);ioctl(pads[i],UI_DEV_DESTROY);close(pads[i]);}return 0;
}

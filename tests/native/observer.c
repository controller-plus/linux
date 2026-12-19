#define _GNU_SOURCE
#include <linux/input.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <sys/ioctl.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static int fds[128],count;
static char paths[128][128],names[128][128];
static int bit(unsigned char *bits,int n){return !!(bits[n/8]&(1<<(n%8)));}
static void scan(void){
 for(int i=0;i<count;i++){char name[128];if(ioctl(fds[i],EVIOCGNAME(sizeof(name)),name)<0){close(fds[i]);count--;fds[i]=fds[count];memcpy(paths[i],paths[count],128);memcpy(names[i],names[count],128);i--;}}
 DIR *dir=opendir("/dev/input");if(!dir)return;struct dirent *e;
 while((e=readdir(dir))){if(strncmp(e->d_name,"event",5))continue;
  char file[128],name[128]={0};snprintf(file,sizeof(file),"/dev/input/%s",e->d_name);
  int known=0;for(int i=0;i<count;i++)if(!strcmp(file,paths[i]))known=1;if(known||count==128)continue;
  int fd=open(file,O_RDONLY|O_NONBLOCK);if(fd<0)continue;
  ioctl(fd,EVIOCGNAME(sizeof(name)),name);if(strncmp(name,"Controller+",11)){close(fd);continue;}
  snprintf(paths[count],128,"%s",file);snprintf(names[count],128,"%s",name);fds[count++]=fd;
  unsigned char keys[(KEY_MAX+8)/8]={0},axes[(ABS_MAX+8)/8]={0};
  ioctl(fd,EVIOCGBIT(EV_KEY,sizeof(keys)),keys);ioctl(fd,EVIOCGBIT(EV_ABS,sizeof(axes)),axes);
  printf("{\"type\":\"device\",\"name\":\"%s\",\"path\":\"%s\",\"keys\":[",name,file);
  int comma=0;for(int k=0;k<=KEY_MAX;k++)if(bit(keys,k))printf("%s%d",comma++?",":"",k);
  printf("],\"axes\":[");comma=0;for(int k=0;k<=ABS_MAX;k++)if(bit(axes,k)){struct input_absinfo a={0};ioctl(fd,EVIOCGABS(k),&a);printf("%s{\"code\":%d,\"min\":%d,\"max\":%d}",comma++?",":"",k,a.minimum,a.maximum);}
  puts("]}");
 }
 closedir(dir);
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);fcntl(0,F_SETFL,O_NONBLOCK);
 Display *d=XOpenDisplay(NULL);if(!d){puts("{\"type\":\"fatal\",\"error\":\"no X display\"}");return 1;}
 Window w=XCreateSimpleWindow(d,DefaultRootWindow(d),50,50,500,200,0,0,0xffffff);
 XSelectInput(d,w,KeyPressMask|KeyReleaseMask|StructureNotifyMask);XMapWindow(d,w);XSync(d,False);XSetInputFocus(d,w,RevertToParent,CurrentTime);XFlush(d);
 char text[4096]="";size_t used=0;puts("{\"type\":\"ready\"}");
 for(;;){
  char cmd[64];ssize_t n=read(0,cmd,sizeof(cmd));if(n==0)break;if(n>0){used=0;text[0]=0;XSetInputFocus(d,w,RevertToParent,CurrentTime);XFlush(d);puts("{\"type\":\"cleared\"}");}
  scan();
  for(int i=0;i<count;i++){struct input_event events[64];ssize_t got;
   while((got=read(fds[i],events,sizeof(events)))>0)for(int j=0;j<got/(ssize_t)sizeof(events[0]);j++)if(events[j].type!=EV_SYN)
    printf("{\"type\":\"evdev\",\"name\":\"%s\",\"eventType\":%d,\"code\":%d,\"value\":%d}\n",names[i],events[j].type,events[j].code,events[j].value);
  }
  while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==KeyPress){char buf[64];KeySym sym;int n=XLookupString(&e.xkey,buf,sizeof(buf),&sym,NULL);
   if(sym==XK_BackSpace){if(used)text[--used]=0;}else if(n>0&&used+(size_t)n<sizeof(text)){memcpy(text+used,buf,n);used+=n;text[used]=0;}
   printf("{\"type\":\"text\",\"value\":\"");for(size_t k=0;k<used;k++){unsigned char c=text[k];if(c=='"'||c=='\\')putchar('\\');if(c<32||c>126)printf("\\u%04x",c);else putchar(c);}puts("\"}");
  }}
  struct timespec delay={0,10000000};nanosleep(&delay,NULL);
 }
 for(int i=0;i<count;i++)close(fds[i]);XCloseDisplay(d);return 0;
}

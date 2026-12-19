/* Local audio only. Each voice owns a child process, never a shell. */
typedef struct { pid_t pid; char id[25],file[4097]; double volume; int loop; } DeckSound;
static DeckSound deck_sounds[16];
static pid_t sound_start(const DeckSound *voice) {
 pid_t parent=getpid(),pid=fork();
 if(pid!=0)return pid;
 prctl(PR_SET_PDEATHSIG,SIGTERM);if(getppid()!=parent)_exit(1);
 int fd=open("/dev/null",O_RDWR);if(fd>=0){dup2(fd,0);dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}
 char volume[48];snprintf(volume,sizeof(volume),"--volume=%u",(unsigned)(voice->volume*65536));
 execlp("paplay","paplay",volume,voice->file,(char*)NULL);
 snprintf(volume,sizeof(volume),"--volume=%.6f",voice->volume);
 execlp("pw-play","pw-play",volume,voice->file,(char*)NULL);_exit(127);
}
static void sound_stop(DeckSound *v){if(v->pid>0){kill(v->pid,SIGKILL);waitpid(v->pid,NULL,0);}memset(v,0,sizeof(*v));}
static void sound_tick(void){
 for(int i=0;i<16;i++)if(deck_sounds[i].pid>0){int status=0;pid_t result=waitpid(deck_sounds[i].pid,&status,WNOHANG);if(result==deck_sounds[i].pid){
  if(deck_sounds[i].loop&&WIFEXITED(status)&&WEXITSTATUS(status)==0){deck_sounds[i].pid=sound_start(&deck_sounds[i]);if(deck_sounds[i].pid>0)continue;}
  if(!WIFEXITED(status)||WEXITSTATUS(status)!=0)puts("{\"type\":\"error\",\"code\":\"sound_unavailable\"}");
  printf("{\"type\":\"sound-state\",\"id\":\"%s\",\"playing\":false}\n",deck_sounds[i].id);memset(&deck_sounds[i],0,sizeof(DeckSound));fflush(stdout);
 }}
}
/* The sound's key or deck was deleted: stop its voices (nothing could stop a loop any more). */
static void sound_stop_command(const char *json){
 char id[25]={0};if(!string_value(json,"id",id,sizeof(id))||!id[0])return;
 for(int i=0;i<16;i++)if(deck_sounds[i].pid>0&&!strcmp(deck_sounds[i].id,id))sound_stop(&deck_sounds[i]);
}
static void sound_command(const char *json){
 char id[25],file[4097],mode[16];double volume=number(json,"volume",1);
 if(!string_value(json,"id",id,sizeof(id))||!id[0]||!string_value(json,"file",file,sizeof(file))||file[0]!='/'||!string_value(json,"mode",mode,sizeof(mode))||volume<0||volume>1)return;
 for(const char *p=id;*p;p++)if(!((*p>='A'&&*p<='Z')||(*p>='a'&&*p<='z')||(*p>='0'&&*p<='9')||*p=='-'||*p=='_'))return;
 if(strcmp(mode,"play")&&strcmp(mode,"toggle")&&strcmp(mode,"loop"))return;
 sound_tick();int stopped=0;
 if(strcmp(mode,"play"))for(int i=0;i<16;i++)if(deck_sounds[i].pid>0&&!strcmp(deck_sounds[i].id,id)){sound_stop(&deck_sounds[i]);stopped=1;}
 /* A second press stops a toggled or looping sound (a loop plays until pressed again). */
 if(stopped){printf("{\"type\":\"sound-state\",\"id\":\"%s\",\"playing\":false}\n",id);return;}
 for(int i=0;i<16;i++)if(!deck_sounds[i].pid){DeckSound *v=&deck_sounds[i];snprintf(v->id,sizeof(v->id),"%s",id);snprintf(v->file,sizeof(v->file),"%s",file);v->volume=volume;v->loop=!strcmp(mode,"loop");v->pid=sound_start(v);if(v->pid>0){printf("{\"type\":\"sound-state\",\"id\":\"%s\",\"playing\":true}\n",id);return;}memset(v,0,sizeof(*v));break;}
 puts("{\"type\":\"error\",\"code\":\"sound_unavailable\"}");
}
static void sound_shutdown(void){for(int i=0;i<16;i++)sound_stop(&deck_sounds[i]);}

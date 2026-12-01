#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <errno.h>
#ifdef __QNX__
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/iofunc.h>
#include <sys/resmgr.h>
#include <sys/netmgr.h>
#include <sched.h>
#include <signal.h>
#endif

/* Times are monotonic nanoseconds; release jitter and slack include wake-up delay. */
typedef struct { const char *name; int period, deadline, work, priority; } task;
static task packs[3][3] = {
 {{"Dose scheduler",100,80,12,24},{"Flow observer",160,120,16,20},{"Alarm scan",240,180,10,18}},
 {{"Motion control",80,65,10,24},{"Pose estimator",120,95,18,21},{"Safety envelope",200,150,14,19}},
 {{"Brake monitor",80,60,9,24},{"Wheel observer",140,110,14,21},{"Health monitor",240,180,12,18}}
};
static int scenario, overload, cycles = 0;
static pthread_mutex_t out_lock = PTHREAD_MUTEX_INITIALIZER;
static int64_t ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (int64_t)t.tv_sec*1000000000LL+t.tv_nsec; }
static void sleep_until(int64_t n) { struct timespec t={n/1000000000LL,n%1000000000LL}; while(clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&t,NULL)==EINTR) {} }
#ifdef __QNX__
/* The resource manager exposes a conventional device endpoint. Telemetry currently
 * travels on stdout; the device provides discovery and standard I/O semantics.
 * A telemetry read needs an OCB-aware read handler and snapshot lifetime/offset
 * semantics validated against a real QNX resource manager; it is not implemented. */
static void *device(void *unused) {
 (void)unused; dispatch_t *d=dispatch_create(); if(!d) return NULL;
 static resmgr_connect_funcs_t cf; static resmgr_io_funcs_t io; static iofunc_attr_t attr;
 resmgr_attr_t ra={0}; ra.nparts_max=1; ra.msg_max_size=2048;
 iofunc_func_init(_RESMGR_CONNECT_NFUNCS,&cf,_RESMGR_IO_NFUNCS,&io);
 iofunc_attr_init(&attr,S_IFNAM|0666,NULL,NULL);
 if(resmgr_attach(d,&ra,"/dev/isochron",_FTYPE_ANY,0,&cf,&io,&attr)==-1) { perror("resmgr_attach"); return NULL; }
 dispatch_context_t *ctx=dispatch_context_alloc(d); if(!ctx) return NULL;
 while((ctx=dispatch_block(ctx))) dispatch_handler(ctx); return NULL;
}
typedef struct { int type; } ping;
static int chid, coid;
/* One outstanding pulse per worker; receiver timestamps delivery, never a guess. */
static pthread_mutex_t pulse_lock = PTHREAD_MUTEX_INITIALIZER;
static struct { int pending; int64_t sent; double latency; } pulses[3];
static void *receiver(void *unused) {
 (void)unused; union { struct _pulse pulse; ping p; } msg;
 for (;;) {
  int id=MsgReceive(chid,&msg,sizeof(msg),NULL); int64_t received=ns();
  if(id>0) MsgReply(id,EOK,NULL,0);
  else if(id==0 && msg.pulse.code==_PULSE_CODE_MINAVAIL && msg.pulse.value.sival_int>=0 && msg.pulse.value.sival_int<3) {
   int i=msg.pulse.value.sival_int; pthread_mutex_lock(&pulse_lock);
   if(pulses[i].pending) { pulses[i].latency=(received-pulses[i].sent)/1e6; pulses[i].pending=0; }
   pthread_mutex_unlock(&pulse_lock);
  }
 }
 return NULL;
}
static double pulse_probe(int i) {
 pthread_mutex_lock(&pulse_lock);
 double result=pulses[i].latency;
 if(!pulses[i].pending) {
  pulses[i].pending=1; pulses[i].sent=ns();
  if(MsgSendPulse(coid,SIGEV_PULSE_PRIO_INHERIT,_PULSE_CODE_MINAVAIL,i)==-1) pulses[i].pending=0;
 }
 pthread_mutex_unlock(&pulse_lock); return result;
}
static double ipc_probe(void) {
 ping p={1}; uint64_t timeout=20000000ULL; int64_t a=ns();
 if(TimerTimeout(CLOCK_MONOTONIC,_NTO_TIMEOUT_SEND|_NTO_TIMEOUT_REPLY,NULL,&timeout,NULL)==-1) return -1;
 if(MsgSend(coid,&p,sizeof(p),NULL,0)==-1) return -1;
 return (ns()-a)/1e6;
}
#else
/* The host uses no fabricated QNX IPC measurements. */
static double ipc_probe(void) { return -1; }
static double pulse_probe(int i) { (void)i; return -1; }
#endif
static void *run_task(void *arg) {
 task *t=(task*)arg; unsigned long seq=0, misses=0; int64_t release=ns()+100000000;
#ifdef __QNX__
 struct sched_param sp={0}; sp.sched_priority=t->priority;
 if(pthread_setschedparam(pthread_self(),SCHED_FIFO,&sp)!=0) fprintf(stderr,"Could not set priority for %s\n",t->name);
#endif
 for (;;) {
  sleep_until(release); int64_t start=ns(); double ipc=ipc_probe(); double pulse=pulse_probe((int)(t-packs[scenario]));
  /* Busy work exercises scheduling rather than inventing execution measurements. */
  int work=t->work+(overload && (seq%8>=3 && seq%8<=6) ? t->deadline : 0);
  volatile uint64_t x=1; int64_t until=ns()+(int64_t)work*1000000LL;
  while(ns()<until) { x=x*1664525u+1013904223u; }
  (void)x;
  int64_t end=ns(); double exec=(end-start)/1e6, jitter=(start-release)/1e6;
  double slack=(release+(int64_t)t->deadline*1000000LL-end)/1e6;
  if(slack<0) misses++;
  pthread_mutex_lock(&out_lock);
  printf("{\"task\":\"%s\",\"period_ms\":%d,\"deadline_ms\":%d,\"exec_ms\":%.3f,\"slack_ms\":%.3f,\"jitter_ms\":%.3f,\"priority\":%d,\"ipc_ms\":",t->name,t->period,t->deadline,exec,slack,jitter,t->priority);
  if(ipc<0) printf("null"); else printf("%.3f",ipc);
  printf(",\"pulse_ms\":");
  if(pulse<0) printf("null"); else printf("%.3f",pulse);
  printf(",\"misses\":%lu,\"seq\":%lu,\"monotonic_ms\":%.3f,\"source\":\"%s\"}\n",misses,seq,end/1e6,
#ifdef __QNX__
  "qnx"
#else
  "host-shim"
#endif
  ); fflush(stdout); pthread_mutex_unlock(&out_lock);
  seq++; if(cycles && seq>=(unsigned)cycles) break;
  release+=(int64_t)t->period*1000000LL;
  /* Skip expired releases: never silently create a backlog of fake jobs. */
  while(release<ns()) release+=(int64_t)t->period*1000000LL;
 }
 return NULL;
}
int main(int argc,char **argv) {
 for(int i=1;i<argc;i++) { if(!strcmp(argv[i],"--scenario") && i+1<argc) scenario=atoi(argv[++i]); else if(!strcmp(argv[i],"--overload")) overload=1; else if(!strcmp(argv[i],"--cycles") && i+1<argc) cycles=atoi(argv[++i]); else { fprintf(stderr,"Usage: %s [--scenario 0..2] [--overload] [--cycles N]\n",argv[0]); return 2; } }
 if(scenario<0||scenario>2||cycles<0) return 2;
#ifdef __QNX__
 fprintf(stderr,"Isochron QNX target agent\n"); pthread_t dev,recv; pthread_create(&dev,NULL,device,NULL);
 for(int i=0;i<3;i++) pulses[i].latency=-1;
 chid=ChannelCreate(0); if(chid==-1 || (coid=ConnectAttach(ND_LOCAL_NODE,0,chid,_NTO_SIDE_CHANNEL,0))==-1) { perror("QNX channel"); return 1; } pthread_create(&recv,NULL,receiver,NULL);
#else
 fprintf(stderr,"Isochron host shim — not QNX\n");
#endif
 pthread_t threads[3]; for(int i=0;i<3;i++) if(pthread_create(&threads[i],NULL,run_task,&packs[scenario][i])) return 1;
 for(int i=0;i<3;i++) pthread_join(threads[i],NULL);
 return 0;
}

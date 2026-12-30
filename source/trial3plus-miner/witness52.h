/* Private testnet instrumentation. Only the opted-in supervisor reads this
 * pipe. No header or proof is passed on to the desktop or a log file.
 * All state is per worker. No filter, nonce, target or work item is changed.
 */
#ifndef QTC_WITNESS52_H
#define QTC_WITNESS52_H
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdint.h>
#include <inttypes.h>

typedef struct {
   int enabled;       /* 0 uninitialized; 1 enabled; -1 disabled */
   unsigned w;
   unsigned char previous[76], target_le[32];
   char target[65];
   uint64_t nonces[289], callbacks[289];
} witness52_state;
static _Thread_local witness52_state wm;

static void wm_hex(char *out,const unsigned char *data,size_t bytes,bool reverse) {
   static const char digits[]="0123456789abcdef";
   for(size_t j=0;j<bytes;++j){
      unsigned v=data[reverse ? bytes-1-j : j];
      out[2*j]=digits[v>>4]; out[2*j+1]=digits[v&15];
   }
   out[bytes*2]=0;
}

static void wm_send(const char *line,int len) {
   /* A complete record fits in one atomic pipe write, even on POSIX's
    * minimum PIPE_BUF. Never split a proof across concurrent workers. */
   if (len<=0 || len>=512) _exit(74);
   ssize_t rc;
   do { rc=write(STDERR_FILENO,line,(size_t)len); } while(rc<0 && errno==EINTR);
   if (rc!=len) _exit(74);
}

static void wm_job(int id,const dq_thread *t,const uint32_t *target) {
   if(wm.enabled==0) {
      const char *opt=getenv("QTC_WITNESS_PIPE");
      struct stat s;
      wm.enabled=(!opt_benchmark && opt && !strcmp(opt,"1") &&
         !fstat(STDERR_FILENO,&s) && S_ISFIFO(s.st_mode)) ? 1 : -1;
   }
   if(wm.enabled!=1) return;
   if(t->params.n!=288 || t->params.r!=187 || t->params.gate_multiplier!=24 ||
      t->params.w<1 || t->params.w>288 || t->witness_bytes!=72) _exit(65);
   if(wm.w==(unsigned)t->params.w && !memcmp(wm.previous,t->prefix,76)
       && !memcmp(wm.target_le,target,32)) return;
   wm.w=(unsigned)t->params.w;
   memcpy(wm.previous,t->prefix,76);
   memcpy(wm.target_le,target,32);
   wm_hex(wm.target,wm.target_le,32,true);
   char line[512], header[153];
   wm_hex(header,t->prefix,76,false);
   int n=snprintf(line,sizeof(line),"DQ52 JOB %d %u %s %s\n",id,wm.w,wm.target,header);
   wm_send(line,n);
}

static void wm_proof(int id,const dq_thread *t,bool passes) {
   if(wm.enabled!=1) return;
   ++wm.callbacks[wm.w];
   char line[512], header[161], witness[145];
   wm_hex(header,t->prefix,80,false);
   wm_hex(witness,t->witness,72,false);
   int n=snprintf(line,sizeof(line),"DQ52 PROOF %d %u %s %s %s %d\n",
                  id,wm.w,wm.target,header,witness,(int)passes);
   wm_send(line,n);
}

static void wm_count(int id,uint64_t scanned) {
   if(wm.enabled!=1) return;
   wm.nonces[wm.w]+=scanned;
   char line[512];
   int n=snprintf(line,sizeof(line),"DQ52 COUNT %d %u %" PRIu64 " %" PRIu64 "\n",
     id,wm.w,wm.nonces[wm.w],wm.callbacks[wm.w]);
   wm_send(line,n);
}
#endif

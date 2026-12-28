/*
 * HOME ROVER Tiny AI baseline benchmark
 * Portable C99; no external libraries, heap allocation, NEON, or Python.
 * This is a phrase/keyword baseline, NOT an LLM or trained neural network.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/resource.h>

typedef struct { const char *phrase; const char *intent; int weight; } Rule;
static const Rule rules[] = {
  {"dung lai", "ROBOT_STOP", 10}, {"dung", "ROBOT_STOP", 7},
  {"stop", "ROBOT_STOP", 10}, {"khong di nua", "ROBOT_STOP", 10},
  {"di thang", "ROBOT_MOVE", 8}, {"tien len", "ROBOT_MOVE", 8},
  {"di lui", "ROBOT_MOVE", 8}, {"re trai", "ROBOT_MOVE", 8},
  {"re phai", "ROBOT_MOVE", 8}, {"quay trai", "ROBOT_MOVE", 8},
  {"quay phai", "ROBOT_MOVE", 8}, {"xoay", "ROBOT_MOVE", 5},
  {"quay ve", "CAMERA_HOME", 9}, {"ve vi tri goc", "CAMERA_HOME", 10},
  {"camera quay trai", "CAMERA_PAN", 9}, {"camera quay phai", "CAMERA_PAN", 9},
  {"nhin sang trai", "CAMERA_PAN", 7}, {"nhin sang phai", "CAMERA_PAN", 7},
  {"tim nguoi", "VISION_FIND", 9}, {"tim me", "VISION_FIND", 8},
  {"tim toi", "VISION_FIND", 8}, {"phat hien nguoi", "VISION_DETECT_PERSON", 10},
  {"co ai khong", "VISION_DETECT_PERSON", 7}, {"kiem tra phong", "VISION_DETECT_PERSON", 6},
  {"trang thai", "HOME_STATUS", 8}, {"tinh trang", "HOME_STATUS", 8},
  {"robot dang lam gi", "HOME_STATUS", 9}
};
#define NR (sizeof(rules)/sizeof(rules[0]))
#define MAX_TEXT 192

static void normalize_ascii(const char *src, char *dst, size_t cap) {
  size_t i=0;
  while (*src && i+1<cap) {
    unsigned char c=(unsigned char)*src++;
    if (c>='A' && c<='Z') c=(unsigned char)(c+32);
    /* UTF-8 Vietnamese bytes are skipped in this baseline. */
    if (c>=128) c=' ';
    if ((c>='a'&&c<='z') || (c>='0'&&c<='9')) dst[i++]=(char)c;
    else if (i && dst[i-1]!=' ') dst[i++]=' ';
  }
  while (i && dst[i-1]==' ') --i;
  dst[i]='\0';
}
static int contains(const char *s, const char *p) {
  size_t n=strlen(p); const char *q=s;
  while ((q=strstr(q,p))!=NULL) {
    int left=(q==s || q[-1]==' ');
    int right=(q[n]=='\0' || q[n]==' ');
    if(left&&right) return 1;
    q+=n;
  }
  return 0;
}
static const char *classify(const char *text, int *score) {
  char norm[MAX_TEXT]; int best=0; const char *intent="UNKNOWN";
  normalize_ascii(text,norm,sizeof(norm));
  for (size_t i=0;i<NR;i++) if (!strcmp(rules[i].intent,"ROBOT_STOP") &&
      contains(norm,rules[i].phrase)) { *score=rules[i].weight; return "ROBOT_STOP"; }
  for (size_t i=0;i<NR;i++) if (contains(norm,rules[i].phrase) && rules[i].weight>best) {
    best=rules[i].weight; intent=rules[i].intent;
  }
  *score=best; return intent;
}
static double now_ms(void) {
  struct timespec t;
  if (clock_gettime(CLOCK_MONOTONIC,&t)!=0) return 0.0;
  return (double)t.tv_sec*1000.0+(double)t.tv_nsec/1000000.0;
}
static int cmp_double(const void *a,const void *b) {
  double x=*(const double*)a,y=*(const double*)b;
  return (x>y)-(x<y);
}
int main(int argc,char **argv) {
  long iterations=10000; char *end=NULL;
  if(argc==3 && !strcmp(argv[1],"--iterations")) {
    iterations=strtol(argv[2],&end,10);
    if(!end || *end || iterations<1 || iterations>10000000) {
      fprintf(stderr,"invalid iterations\n"); return 2;
    }
  } else if(argc!=1) {
    fprintf(stderr,"usage: %s [--iterations N]\n",argv[0]); return 2;
  }
  static const char *samples[]={
    "dung lai", "di thang", "re trai", "camera quay phai",
    "tim nguoi", "phat hien nguoi", "quay ve vi tri goc",
    "trang thai robot", "xin chao robot", "dung lai ngay"
  };
  const size_t ns=sizeof(samples)/sizeof(samples[0]);
  double *lat=(double*)malloc((size_t)iterations*sizeof(double));
  if(!lat){perror("malloc");return 3;}
  volatile unsigned long sink=0;
  double total0=now_ms();
  for(long i=0;i<iterations;i++) {
    int score=0; double t0=now_ms();
    const char *intent=classify(samples[(size_t)i%ns],&score);
    double t1=now_ms(); lat[i]=t1-t0;
    sink+=(unsigned long)score+(unsigned long)strlen(intent);
  }
  double total1=now_ms();
  qsort(lat,(size_t)iterations,sizeof(double),cmp_double);
  struct rusage ru; long rss_kb=-1;
  if(getrusage(RUSAGE_SELF,&ru)==0) rss_kb=ru.ru_maxrss;
  printf("engine=hr_tiny_ai_baseline_v1\n");
  printf("iterations=%ld samples=%lu\n",iterations,(unsigned long)ns);
  printf("elapsed_ms=%.3f throughput_per_sec=%.2f\n",total1-total0,
    (total1>total0)?(double)iterations*1000.0/(total1-total0):0.0);
  printf("latency_ms_avg=%.6f p50=%.6f p95=%.6f p99=%.6f\n",
    (total1-total0)/(double)iterations,lat[(iterations-1)*50/100],
    lat[(iterations-1)*95/100],lat[(iterations-1)*99/100]);
  printf("peak_rss_kb=%ld checksum=%lu\n",rss_kb,sink);
  printf("note=keyword baseline; not neural inference; RSS units are platform-dependent\n");
  free(lat); return 0;
}

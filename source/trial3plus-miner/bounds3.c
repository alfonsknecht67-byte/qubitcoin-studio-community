/* Synthetic unit tests ONLY. Inject known syndrome vectors directly at the
 * join boundary, never into a mining job or the measured nonce stream.
 * The two list symbols lie on opposite sides. Add one non-window pivot
 * per other qubit to reach exactly w-1, w or w+1 physical positions.
 */
#include <stdio.h>
#include "algo/deqode/deqode-stern.c"
enum { N=288, R=187, B=4097, NW=5, RW=3 };
struct expected {
    uint64_t x[NW],z[NW];
    int seen,weight;
};

struct control {
    struct expected known[B];
    const dq_code *code;
    uint64_t syndrome[B*RW];
    int bound;
    int checked;
};

static void add(struct expected *e,int q,int type)
{
    uint64_t bit=UINT64_C(1)<<(q%64);
    if ((e->x[q/64]|e->z[q/64])&bit) abort();
    if (type&1) e->x[q/64]|=bit;
    if (type&2) e->z[q/64]|=bit;
    e->weight++;
}

static void target(const dq_code *code, const uint64_t *x,const uint64_t *z,uint64_t *syn)
{
    for(int q=0;q<N;q++) {
        const uint64_t mask=UINT64_C(1)<<(q%64);
        if (x[q/64]&mask) xor_words(syn,dq_column_syndrome(code,q),RW);
        if (z[q/64]&mask) xor_words(syn,dq_column_syndrome(code,q+N),RW);
    }
}

static bool check(void *ctx,size_t i,const uint64_t *x,const uint64_t *z)
{
    struct control *t=ctx;
    if (i>=B) abort();
    struct expected *e=&t->known[i];
    int weight=0;
    for(int k=0;k<NW;k++) weight+=__builtin_popcountll(x[k]|z[k]);
    uint64_t s[RW]={0};
    target(t->code,x,z,s);
    if (weight>t->bound || memcmp(s,t->syndrome+i*RW,sizeof(s))) abort();
    if (!memcmp(x,e->x,sizeof(e->x)) && !memcmp(z,e->z,sizeof(e->z))) e->seen++;
    t->checked++;
    return false;
}

int main(void)
{
    dq_code code={0};
    uint8_t seed[32]={0};
    if (!dq_code_alloc(&code,N,R)) return 2;
    for(int iweight=0;iweight<3;iweight++) { const int w=(int[]){35,36,44}[iweight];
        const dq_params params={N,R,w,24};
        const dq_tuning tuning={.batch=B};
        struct dq_solver *s=dq_solver_new(&params,&tuning,573201+w);
        if (!s) return 3;
        int npos=0,nneg=0,all=0;
        for(int iter=0;iter<8;iter++) {
            seed[0]=(unsigned char)(iter+1);
            dq_derive_columns(&code,seed,sizeof(seed),24);
            if(!dq_solver_new_information_set(s,&code) || !s->use_projection
               || s->left_count>=B || s->tuning.left_order!=1 || s->tuning.right_order!=1) return 4;
            struct control t={.code=&code,.bound=w};
            int blocked[2*N]={0};
            for(int j=0;j<s->window_bits;j++) blocked[s->window_columns[j]]=1;
            for(int i=0;i<B;i++) {
                struct expected *e=&t.known[i];
                int left=s->group_order[i%s->split];
                int right=s->group_order[s->split+(i/(s->split))%(s->group_count-s->split)];
                int groups[2]={left,right};
                for(int g=0;g<2;g++) {
                    int j=groups[g];
                    dq_symbol a=s->symbols[s->group_start[j]+(i+g+iter)%(s->group_start[j+1]-s->group_start[j])];
                    add(e,a.qubit,a.type);
                }
                int goal=w-1+(i%3);
                for(int j=0;j<N && e->weight<goal;j++) {
                    int q=(j+5*i+iter)%N;
                    if ((e->x[q/64]|e->z[q/64]) & (UINT64_C(1)<<(q%64))) continue;
                    int type=(s->independent[q]&&!blocked[q]) + 2*(s->independent[q+N]&&!blocked[q+N]);
                    if(type) add(e,q,type==3 ? 1+(j+i)%3 : type);
                }
                if(e->weight!=goal) return 5;
                target(&code,e->x,e->z,t.syndrome+i*RW);
            }
            double progress=0;
            volatile uint8_t cancel=1;
            if(dq_solver_join_batch(s,t.syndrome,B,check,&t,&cancel,&progress) || progress!=0 || t.checked) return 8;
            cancel=0;
            if(dq_solver_join_batch(s,t.syndrome,B,check,&t,&cancel,&progress) || progress!=1) return 6;
            for(int j=0;j<B;j++) {
                int allowed=t.known[j].weight<=w;
                if(t.known[j].seen!=allowed) return 7;
                if(allowed) npos++; else nneg++;
            }
            all+=t.checked;
        }
        printf("%d %d %d %d\n",w,npos,nneg,all);
        dq_solver_free(s);
    }
    dq_code_free(&code);
    return 0;
}

/*
 * DUAL compiler — initial bytecode compiler and VM.
 * ISO C11, no third-party dependencies.
 *
 * Supported subset is documented in docs/SYNTAX.md.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>

#define MAX_TOKENS 65536
#define MAX_CODE   65536
#define MAX_VARS   4096
#define MAX_STACK  8192

typedef enum {
    T_EOF, T_NL, T_ID, T_NUM,
    T_TASK, T_LET, T_PRINT,
    T_LP='(', T_RP=')', T_PLUS='+', T_MINUS='-', T_STAR='*',
    T_SLASH='/', T_PERCENT='%', T_SEMI=';'
} TokenKind;

typedef struct { TokenKind kind; char text[128]; long long number; int line, col; } Token;
static Token tokens[MAX_TOKENS];
static size_t ntok, pos;
static int error_count;

typedef enum {
    OP_PUSH=1, OP_LOAD, OP_STORE, OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_NEG, OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE, OP_PRINT, OP_HALT
} Op;
typedef struct { uint8_t op; int64_t arg; } Ins;
static Ins code[MAX_CODE];
static size_t ncode;
typedef struct { char name[128]; int slot; } Var;
static Var vars[MAX_VARS];
static int nvars, next_slot;

static void diagnostic(int line, int col, const char *msg) {
    fprintf(stderr, "DUAL:E%03d:%d:%d: %s\n", 1, line, col, msg);
    error_count++;
}
static int isword0(int c) { return isalpha((unsigned char)c) || c=='_'; }
static int isword(int c) { return isalnum((unsigned char)c) || c=='_'; }

static void add_token(TokenKind k, const char *s, size_t n, int line, int col, long long v) {
    if (ntok >= MAX_TOKENS) { diagnostic(line,col,"demasiados tokens"); return; }
    Token *t=&tokens[ntok++]; t->kind=k; t->line=line; t->col=col; t->number=v;
    size_t z=n<sizeof t->text-1?n:sizeof t->text-1;
    if (s && z) memcpy(t->text,s,z);
    t->text[z]=0;
}
static void lex(const char *s) {
    int line=1,col=1;
    for (size_t i=0;s[i];) {
        unsigned char c=(unsigned char)s[i];
        if (c==' ' || c=='\t' || c=='\r') { i++; col++; continue; }
        if (c=='\n') { add_token(T_NL,"",0,line,col,0); i++; line++; col=1; continue; }
        if (c=='/' && s[i+1]=='/') { while(s[i] && s[i]!='\n'){i++;col++;} continue; }
        if (isword0(c)) {
            size_t b=i; int cc=col;
            while(isword((unsigned char)s[i])){i++;col++;}
            size_t n=i-b; TokenKind k=T_ID;
            if ((n==5 && !memcmp(s+b,"tarea",5)) || (n==4 && !memcmp(s+b,"task",4))) k=T_TASK;
            else if ((n==3 && !memcmp(s+b,"sea",3)) || (n==3 && !memcmp(s+b,"let",3))) k=T_LET;
            else if ((n==8 && !memcmp(s+b,"imprimir",8)) || (n==5 && !memcmp(s+b,"print",5))) k=T_PRINT;
            add_token(k,s+b,n,line,cc,0); continue;
        }
        if (isdigit(c)) {
            size_t b=i; int cc=col;
            while(isdigit((unsigned char)s[i])){i++;col++;}
            errno=0; char tmp[128]; size_t n=i-b;
            if(n>=sizeof tmp){diagnostic(line,cc,"literal numerico demasiado largo");continue;}
            memcpy(tmp,s+b,n);tmp[n]=0; long long v=strtoll(tmp,NULL,10);
            if(errno==ERANGE) diagnostic(line,cc,"literal fuera del rango int64");
            add_token(T_NUM,tmp,n,line,cc,v); continue;
        }
        int cc=col;
        if (s[i]==':' && s[i+1]=='=') { add_token(T_ID,":=",2,line,cc,0); i+=2;col+=2;continue; }
        if ((s[i]=='!' || s[i]=='<' || s[i]=='>') && s[i+1]=='=') {
            char q[3]={s[i],s[i+1],0}; add_token(T_ID,q,2,line,cc,0);i+=2;col+=2;continue;
        }
        if (strchr("()+-*/%;",s[i])) { add_token((TokenKind)(unsigned char)s[i],s+i,1,line,cc,0);i++;col++;continue; }
        if (s[i]=='=' || s[i]=='<' || s[i]=='>') { add_token(T_ID,s+i,1,line,cc,0);i++;col++;continue; }
        diagnostic(line,cc,"caracter no reconocido"); i++;col++;
    }
    add_token(T_EOF,"",0,line,col,0);
}
static Token *cur(void){return &tokens[pos];}
static int accept(TokenKind k){if(cur()->kind==k){pos++;return 1;}return 0;}
static int accept_text(const char *s){if(cur()->kind==T_ID && !strcmp(cur()->text,s)){pos++;return 1;}return 0;}
static int expect(TokenKind k,const char *m){if(accept(k))return 1;diagnostic(cur()->line,cur()->col,m);return 0;}
static int emit(Op op,int64_t arg){if(ncode>=MAX_CODE){diagnostic(cur()->line,cur()->col,"programa demasiado grande");return 0;}code[ncode++]=(Ins){(uint8_t)op,arg};return 1;}
static int find_var(const char *s){for(int i=0;i<nvars;i++)if(!strcmp(vars[i].name,s))return vars[i].slot;return -1;}
static int precedence(Token *t) {
    if(t->kind==T_STAR||t->kind==T_SLASH||t->kind==T_PERCENT)return 20;
    if(t->kind==T_PLUS||t->kind==T_MINUS)return 10;
    if(t->kind==T_ID && (!strcmp(t->text,"=")||!strcmp(t->text,"!=")||!strcmp(t->text,"<")||!strcmp(t->text,"<=")||!strcmp(t->text,">")||!strcmp(t->text,">=")))return 5;
    return -1;
}
static Op binop(Token *t) {
    if(t->kind==T_PLUS)return OP_ADD;if(t->kind==T_MINUS)return OP_SUB;
    if(t->kind==T_STAR)return OP_MUL;if(t->kind==T_SLASH)return OP_DIV;if(t->kind==T_PERCENT)return OP_MOD;
    if(!strcmp(t->text,"="))return OP_EQ;if(!strcmp(t->text,"!="))return OP_NE;
    if(!strcmp(t->text,"<"))return OP_LT;if(!strcmp(t->text,"<="))return OP_LE;
    if(!strcmp(t->text,">"))return OP_GT;return OP_GE;
}
static int expression(int minp);
static int primary(void) {
    Token t=*cur();
    if(accept(T_NUM))return emit(OP_PUSH,(int64_t)t.number);
    if(accept(T_MINUS)){if(!primary())return 0;return emit(OP_NEG,0);}
    if(accept(T_LP)){if(!expression(0))return 0;return expect(T_RP,"se esperaba ')'");}
    if(cur()->kind==T_ID){
        pos++;int slot=find_var(t.text);
        if(slot<0){diagnostic(t.line,t.col,"variable no declarada");return 0;}
        return emit(OP_LOAD,slot);
    }
    diagnostic(t.line,t.col,"se esperaba una expresion");return 0;
}
static int expression(int minp) {
    if(!primary())return 0;
    for(;;){int p=precedence(cur());if(p<minp)break;Token t=*cur();pos++;
        if(!expression(p+1))return 0;emit(binop(&t),0);
    }return 1;
}
static void skip_lines(void){while(accept(T_NL)||accept(T_SEMI)){}}
static int parse_program(void) {
    skip_lines();
    if(!expect(T_TASK,"el archivo debe comenzar con 'tarea main()' o 'task main()'"))return 0;
    if(cur()->kind!=T_ID || strcmp(cur()->text,"main")){diagnostic(cur()->line,cur()->col,"la funcion de entrada debe llamarse main");return 0;}pos++;
    if(!expect(T_LP,"se esperaba '(' despues de main")||!expect(T_RP,"se esperaba ')'"))return 0;
    skip_lines();
    while(cur()->kind!=T_EOF && !error_count) {
        if(accept(T_LET)){
            Token name=*cur();if(!expect(T_ID,"se esperaba nombre de variable"))break;
            if(find_var(name.text)>=0){diagnostic(name.line,name.col,"variable ya declarada");break;}
            if(!accept_text(":=")){diagnostic(cur()->line,cur()->col,"se esperaba ':=' para inicializar");break;}
            if(!expression(0))break;
            if(nvars>=MAX_VARS){diagnostic(name.line,name.col,"demasiadas variables");break;}
            int slot=next_slot++;strcpy(vars[nvars].name,name.text);vars[nvars++].slot=slot;emit(OP_STORE,slot);
        } else if(accept(T_PRINT)){
            if(!expect(T_LP,"se esperaba '(' despues de print"))break;
            if(!expression(0))break;
            if(!expect(T_RP,"se esperaba ')' despues de la expresion"))break;
            emit(OP_PRINT,0);
        } else {diagnostic(cur()->line,cur()->col,"sentencia no soportada en DUAL 0.1");break;}
        if(cur()->kind!=T_NL && cur()->kind!=T_SEMI && cur()->kind!=T_EOF){diagnostic(cur()->line,cur()->col,"se esperaba fin de linea");break;}
        skip_lines();
    }
    emit(OP_HALT,0);
    return error_count==0;
}
static int write_bytecode(const char *path) {
    FILE *f=fopen(path,"wb");if(!f){perror(path);return 0;}
    const unsigned char magic[8]={'D','U','A','L','B','C','0','1'};
    int ok=fwrite(magic,1,8,f)==8;
    uint32_t count=(uint32_t)ncode;
    for(int i=0;i<4;i++){unsigned char b=(unsigned char)(count>>(i*8));ok=ok&&fwrite(&b,1,1,f)==1;}
    for(size_t i=0;i<ncode;i++){
        ok=ok&&fwrite(&code[i].op,1,1,f)==1;
        uint64_t v=(uint64_t)code[i].arg;
        for(int j=0;j<8;j++){unsigned char b=(unsigned char)(v>>(j*8));ok=ok&&fwrite(&b,1,1,f)==1;}
    }
    if(fclose(f)!=0)ok=0;if(!ok)fprintf(stderr,"DUAL:E002: no se pudo escribir bytecode\n");return ok;
}
static int run_vm(void) {
    int64_t stack[MAX_STACK],slots[MAX_VARS];size_t sp=0;for(int i=0;i<MAX_VARS;i++)slots[i]=0;
    for(size_t pc=0;pc<ncode;pc++){
        Ins in=code[pc];int64_t a,b,r=0;
        switch(in.op){
        case OP_PUSH: if(sp>=MAX_STACK)goto stackerr;stack[sp++]=in.arg;break;
        case OP_LOAD: if(in.arg<0||in.arg>=MAX_VARS||sp>=MAX_STACK)goto stackerr;stack[sp++]=slots[in.arg];break;
        case OP_STORE: if(!sp||in.arg<0||in.arg>=MAX_VARS)goto stackerr;slots[in.arg]=stack[--sp];break;
        case OP_NEG: if(!sp)goto stackerr;if(stack[sp-1]==LLONG_MIN)goto overflow;stack[sp-1]=-stack[sp-1];break;
        case OP_PRINT: if(!sp)goto stackerr;printf("%lld\n",(long long)stack[--sp]);break;
        case OP_HALT:return 0;
        default:
            if(sp<2)goto stackerr;b=stack[--sp];a=stack[--sp];
            switch(in.op){
            case OP_ADD: if((b>0&&a>LLONG_MAX-b)||(b<0&&a<LLONG_MIN-b))goto overflow;r=a+b;break;
            case OP_SUB: if((b<0&&a>LLONG_MAX+b)||(b>0&&a<LLONG_MIN+b))goto overflow;r=a-b;break;
            case OP_MUL:
                if(a && ((a==-1&&b==LLONG_MIN)||(b==-1&&a==LLONG_MIN)))goto overflow;
                if(a && b && (a==LLONG_MIN ? b!=0 && b!=1 : (a>0 ? (b>0 ? a>LLONG_MAX/b : b<LLONG_MIN/a) : (b>0 ? a<LLONG_MIN/b : a<LLONG_MAX/b))))goto overflow;
                r=a*b;break;
            case OP_DIV: if(!b){fprintf(stderr,"DUAL:E101: division por cero\n");return 1;}if(a==LLONG_MIN&&b==-1)goto overflow;r=a/b;break;
            case OP_MOD: if(!b){fprintf(stderr,"DUAL:E102: modulo por cero\n");return 1;}if(a==LLONG_MIN&&b==-1)r=0;else r=a%b;break;
            case OP_EQ:r=a==b;break;case OP_NE:r=a!=b;break;case OP_LT:r=a<b;break;case OP_LE:r=a<=b;break;case OP_GT:r=a>b;break;case OP_GE:r=a>=b;break;
            default:goto stackerr;
            }stack[sp++]=r;break;
        }
    }return 0;
overflow: fprintf(stderr,"DUAL:E103: desbordamiento aritmetico int64\n");return 1;
stackerr: fprintf(stderr,"DUAL:E199: estado de pila invalido\n");return 1;
}
static char *read_file(const char *path) {
    FILE *f=fopen(path,"rb");if(!f){perror(path);return NULL;}
    if(fseek(f,0,SEEK_END)!=0){fclose(f);return NULL;}long n=ftell(f);if(n<0||n>16*1024*1024){fclose(f);fprintf(stderr,"DUAL: archivo demasiado grande\n");return NULL;}
    rewind(f);char *s=(char*)malloc((size_t)n+1);if(!s){fclose(f);return NULL;}
    size_t got=fread(s,1,(size_t)n,f);fclose(f);s[got]=0;return s;
}
static void usage(void){puts("DUAL compiler 0.1\nUso:\n  dualc check archivo.dual\n  dualc run archivo.dual\n  dualc build archivo.dual -o salida.dub");}
int main(int argc,char **argv) {
    if(argc<3){usage();return 2;}
    const char *cmd=argv[1],*input=argv[2],*output=NULL;
    if(strcmp(cmd,"check")&&strcmp(cmd,"run")&&strcmp(cmd,"build")){usage();return 2;}
    if(!strcmp(cmd,"build")){for(int i=3;i+1<argc;i++)if(!strcmp(argv[i],"-o"))output=argv[i+1];if(!output){fprintf(stderr,"DUAL: build requiere -o archivo.dub\n");return 2;}}
    char *source=read_file(input);if(!source)return 1;
    lex(source);int ok=parse_program();free(source);
    if(!ok||error_count)return 1;
    if(!strcmp(cmd,"check")){puts("DUAL: sintaxis y compilacion correctas");return 0;}
    if(!strcmp(cmd,"build"))return write_bytecode(output)?0:1;
    return run_vm();
}

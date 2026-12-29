#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

static const unsigned char *bytes(const DualParser *p, DualToken t) {
    return p->source->bytes + t.span.offset;
}
static int token_text(const DualParser *p, DualToken t, const char *s) {
    size_t n = strlen(s);
    return t.span.length == n && memcmp(bytes(p,t), s, n) == 0;
}
static DualToken *cur(DualParser *p) { return &p->tokens[p->position]; }
static int is_text(DualParser *p, const char *s) { return token_text(p,*cur(p),s); }
static void fail(DualParser *p, const char *message) {
    if (p->errors) return;
    p->errors = 1;
    p->diagnostic = message;
    p->error_line = cur(p)->line;
    p->error_column = cur(p)->column;
}
static int accept_kind(DualParser *p, DualTokenKind kind) {
    if (cur(p)->kind != kind) return 0;
    ++p->position;
    return 1;
}
static int accept_text(DualParser *p, const char *s) {
    if (cur(p)->kind == DUAL_TOK_EOF || cur(p)->kind == DUAL_TOK_NEWLINE || !is_text(p,s)) return 0;
    ++p->position;
    return 1;
}
static int expect_text(DualParser *p, const char *s, const char *message) {
    if (accept_text(p,s)) return 1;
    fail(p,message);
    return 0;
}
static int expect_kind(DualParser *p, DualTokenKind kind, const char *message) {
    if (accept_kind(p,kind)) return 1;
    fail(p,message);
    return 0;
}
static int new_node(DualParser *p, DualAstKind kind, DualSpan span) {
    size_t i = p->ast.node_count;
    if (i >= DUAL_PARSER_MAX_NODES) { fail(p,"AST capacity exceeded"); return -1; }
    p->ast.nodes[i].kind=kind;
    p->ast.nodes[i].span=span;
    p->ast.nodes[i].first_child=-1;
    p->ast.nodes[i].next_sibling=-1;
    p->ast.nodes[i].integer=0;
    p->ast.nodes[i].op[0]=0;
    ++p->ast.node_count;
    return (int)i;
}
static void append_child(DualParser *p, int parent, int child) {
    int at;
    if(parent<0||child<0)return;
    if(p->ast.nodes[parent].first_child<0) p->ast.nodes[parent].first_child=child;
    else {
        at=p->ast.nodes[parent].first_child;
        while(p->ast.nodes[at].next_sibling>=0) at=p->ast.nodes[at].next_sibling;
        p->ast.nodes[at].next_sibling=child;
    }
}
static int precedence(DualParser *p) {
    if(cur(p)->kind!=DUAL_TOK_OPERATOR)return -1;
    if(is_text(p,"*")||is_text(p,"/")||is_text(p,"%"))return 30;
    if(is_text(p,"+")||is_text(p,"-"))return 20;
    if(is_text(p,"=")||is_text(p,"!=")||is_text(p,"<")||
       is_text(p,"<=")||is_text(p,">")||is_text(p,">="))return 10;
    return -1;
}
static int parse_expression(DualParser *p,int min_precedence);
static int parse_primary(DualParser *p) {
    DualToken t=*cur(p);
    int node;
    if(t.kind==DUAL_TOK_NUMBER) {
        char tmp[96], *end;
        long long value;
        if(t.span.length>=sizeof tmp) { fail(p,"integer literal too long"); return -1; }
        memcpy(tmp,bytes(p,t),t.span.length); tmp[t.span.length]=0;
        if(strchr(tmp,'.')||strchr(tmp,'e')||strchr(tmp,'E')||
           (tmp[0]=='0'&&(tmp[1]=='x'||tmp[1]=='X'||tmp[1]=='b'||tmp[1]=='B'||tmp[1]=='o'||tmp[1]=='O'))||
           strchr(tmp,'_')) { fail(p,"initial parser accepts decimal integer literals only"); return -1; }
        errno=0; value=strtoll(tmp,&end,10);
        if(errno==ERANGE||*end||end==tmp||value<0) { fail(p,"invalid or out-of-range decimal integer"); return -1; }
        ++p->position;
        node=new_node(p,DUAL_AST_INTEGER,t.span);
        if(node>=0)p->ast.nodes[node].integer=(int64_t)value;
        return node;
    }
    if(t.kind==DUAL_TOK_IDENTIFIER) {
        if(is_text(p,"(")||is_text(p,")")) { fail(p,"expected expression"); return -1; }
        ++p->position;
        node=new_node(p,DUAL_AST_NAME,t.span);
        return node;
    }
    if(t.kind==DUAL_TOK_PUNCTUATION && is_text(p,"(")) {
        ++p->position;
        node=parse_expression(p,0);
        if(!expect_text(p,")","expected ')' after expression"))return -1;
        return node;
    }
    if(t.kind==DUAL_TOK_OPERATOR && is_text(p,"-")) {
        ++p->position;
        node=new_node(p,DUAL_AST_UNARY,t.span);
        if(node<0)return -1;
        append_child(p,node,parse_primary(p));
        return p->errors?-1:node;
    }
    fail(p,"expected integer, identifier, unary '-', or parenthesized expression");
    return -1;
}
static int parse_expression(DualParser *p,int min_precedence) {
    int left=parse_primary(p);
    int saw_comparison=0;
    while(!p->errors) {
        int prec=precedence(p), op_node;
        DualToken op;
        if(prec<min_precedence)break;
        if(prec==10 && saw_comparison) { fail(p,"chained comparisons are not allowed"); return -1; }
        if(prec==10) saw_comparison=1;
        op=*cur(p); ++p->position;
        {
            int right=parse_expression(p,prec+1);
            if(right<0)return -1;
            op_node=new_node(p,DUAL_AST_BINARY,op.span);
            if(op_node<0)return -1;
            memcpy(p->ast.nodes[op_node].op,bytes(p,op),op.span.length<3?op.span.length:3);
            p->ast.nodes[op_node].op[op.span.length<3?op.span.length:3]=0;
            append_child(p,op_node,left); append_child(p,op_node,right);
            left=op_node;
        }
    }
    return left;
}
static int parse_statement(DualParser *p,int parent) {
    DualToken start=*cur(p);
    int node,expr;
    if(accept_text(p,"sea")||accept_text(p,"let")) {
        DualToken name=*cur(p);
        if(!expect_kind(p,DUAL_TOK_IDENTIFIER,"expected local variable name"))return 0;
        if(!expect_text(p,":=","expected ':=' after local name"))return 0;
        expr=parse_expression(p,0); if(expr<0)return 0;
        node=new_node(p,DUAL_AST_LET,start.span);
        if(node<0)return 0;
        append_child(p,node,new_node(p,DUAL_AST_NAME,name.span));
        append_child(p,node,expr);
        append_child(p,parent,node);
        return 1;
    }
    if(accept_text(p,"imprimir")||accept_text(p,"print")) {
        if(!expect_text(p,"(","expected '(' after print"))return 0;
        expr=parse_expression(p,0); if(expr<0)return 0;
        if(!expect_text(p,")","expected ')' after print expression"))return 0;
        node=new_node(p,DUAL_AST_PRINT,start.span);
        if(node<0)return 0;
        append_child(p,node,expr); append_child(p,parent,node);
        return 1;
    }
    fail(p,"statement is outside the initial parser subset (let/sea, print/imprimir)");
    return 0;
}
void dual_parser_init(DualParser *p,const DualSource *source) {
    if(!p)return;
    memset(p,0,sizeof *p);
    p->source=source;
    dual_lexer_init(&p->lexer,source);
    p->ast.root=-1;
}
int dual_parser_parse(DualParser *p) {
    size_t i;
    int program,task;
    if(!p||!p->source)return 0;
    while(p->token_count<DUAL_PARSER_MAX_TOKENS &&
          dual_lexer_next(&p->lexer,&p->tokens[p->token_count])) {
        if(p->tokens[p->token_count].kind==DUAL_TOK_ERROR) {
            p->errors=1;p->diagnostic="lexical error";
            p->error_line=p->tokens[p->token_count].line;
            p->error_column=p->tokens[p->token_count].column;return 0;
        }
        if(p->tokens[p->token_count++].kind==DUAL_TOK_EOF)break;
    }
    if(p->token_count==DUAL_PARSER_MAX_TOKENS){p->errors=1;p->diagnostic="token capacity exceeded";return 0;}
    for(i=0;i<p->token_count;i++)if(p->tokens[i].kind==DUAL_TOK_NEWLINE) {
        /* Newlines remain explicit statement separators. */
    }
    while(accept_kind(p,DUAL_TOK_NEWLINE)){}
    if(!accept_text(p,"tarea")&&!accept_text(p,"task")){fail(p,"program must start with task/tarea main()");return 0;}
    if(cur(p)->kind!=DUAL_TOK_IDENTIFIER||!is_text(p,"main")){fail(p,"entry task must be named main");return 0;}
    ++p->position;
    if(!expect_text(p,"(","expected '(' after main")||!expect_text(p,")","main takes no parameters in parser subset"))return 0;
    task=new_node(p,DUAL_AST_TASK,p->tokens[0].span);
    program=new_node(p,DUAL_AST_PROGRAM,p->tokens[0].span);
    if(task<0||program<0)return 0;
    append_child(p,program,task);p->ast.root=program;
    if(!expect_kind(p,DUAL_TOK_NEWLINE,"expected newline after task header"))return 0;
    while(accept_kind(p,DUAL_TOK_NEWLINE)){}
    while(cur(p)->kind!=DUAL_TOK_EOF&&!p->errors) {
        if(!parse_statement(p,task))return 0;
        if(cur(p)->kind!=DUAL_TOK_NEWLINE&&cur(p)->kind!=DUAL_TOK_EOF) {
            fail(p,"expected end of statement");return 0;
        }
        while(accept_kind(p,DUAL_TOK_NEWLINE)){}
    }
    if(cur(p)->kind!=DUAL_TOK_EOF){fail(p,"unexpected trailing tokens");return 0;}
    p->ast.errors=p->errors;
    return p->errors==0;
}
const char *dual_ast_kind_name(DualAstKind k) {
    switch(k) {
    case DUAL_AST_PROGRAM:return "program";case DUAL_AST_TASK:return "task";
    case DUAL_AST_LET:return "let";case DUAL_AST_PRINT:return "print";
    case DUAL_AST_INTEGER:return "integer";case DUAL_AST_NAME:return "name";
    case DUAL_AST_UNARY:return "unary";case DUAL_AST_BINARY:return "binary";
    }
    return "unknown";
}

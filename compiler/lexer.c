#include "lexer.h"
#include <string.h>

int dual_utf8_decode(const unsigned char *s, size_t n,
                     uint32_t *cp, size_t *width) {
    uint32_t v;
    size_t w;
    if (!s || !n || !cp || !width) return 0;
    if (s[0] <= 0x7f) { v=s[0]; w=1; }
    else if (s[0]>=0xc2 && s[0]<=0xdf) {
        if(n<2 || (s[1]&0xc0)!=0x80) return 0;
        v=((uint32_t)(s[0]&0x1f)<<6)|(s[1]&0x3f); w=2;
    } else if(s[0]>=0xe0 && s[0]<=0xef) {
        if(n<3 || (s[1]&0xc0)!=0x80 || (s[2]&0xc0)!=0x80) return 0;
        if((s[0]==0xe0 && s[1]<0xa0)||(s[0]==0xed && s[1]>=0xa0)) return 0;
        v=((uint32_t)(s[0]&0x0f)<<12)|((uint32_t)(s[1]&0x3f)<<6)|(s[2]&0x3f); w=3;
    } else if(s[0]>=0xf0 && s[0]<=0xf4) {
        if(n<4 || (s[1]&0xc0)!=0x80 || (s[2]&0xc0)!=0x80 || (s[3]&0xc0)!=0x80) return 0;
        if((s[0]==0xf0 && s[1]<0x90)||(s[0]==0xf4 && s[1]>0x8f)) return 0;
        v=((uint32_t)(s[0]&7)<<18)|((uint32_t)(s[1]&0x3f)<<12)|((uint32_t)(s[2]&0x3f)<<6)|(s[3]&0x3f); w=4;
    } else return 0;
    *cp=v; *width=w; return 1;
}

void dual_lexer_init(DualLexer *l, const DualSource *s) {
    if (!l) return;
    l->source=s; l->offset=0; l->line=1; l->column=1; l->errors=0;
}
static unsigned char peek(const DualLexer *l, size_t ahead) {
    size_t p=l->offset+ahead;
    return p<l->source->length ? l->source->bytes[p] : 0;
}
static void advance_ascii(DualLexer *l) {
    unsigned char c=l->source->bytes[l->offset++];
    if(c=='\n') { ++l->line; l->column=1; }
    else if(c=='\r') {
        if(l->offset<l->source->length && l->source->bytes[l->offset]=='\n') ++l->offset;
        ++l->line; l->column=1;
    } else ++l->column;
}
static void advance_scalar(DualLexer *l) {
    uint32_t cp; size_t width;
    if (dual_utf8_decode(l->source->bytes+l->offset,
                         l->source->length-l->offset,&cp,&width)) {
        l->offset+=width; ++l->column;
    } else { ++l->offset; ++l->column; ++l->errors; }
}
static int ident_start(unsigned char c) {
    return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_';
}
static int ident_continue(unsigned char c) {
    return ident_start(c)||(c>='0'&&c<='9');
}
static int digit_for(unsigned char c, unsigned base) {
    unsigned v;
    if(c>='0'&&c<='9') v=c-'0';
    else if(c>='a'&&c<='f') v=c-'a'+10;
    else if(c>='A'&&c<='F') v=c-'A'+10;
    else return 0;
    return v<base;
}
static int number_candidate(unsigned char c) { return ident_continue(c)||c=='.'; }
static int is_op(unsigned char c) {
    return c=='+'||c=='-'||c=='*'||c=='/'||c=='%'||c=='='||c=='!'||
           c=='<'||c=='>'||c=='&'||c=='|'||c=='^'||c=='~'||c==':';
}
static int is_punct(unsigned char c) {
    return c=='('||c==')'||c=='['||c==']'||c=='{'||c=='}'||
           c==','||c==';'||c=='.'||c=='@'||c=='#'||c=='?';
}
static int scan_quoted(DualLexer *l, DualToken *t, unsigned char quote) {
    size_t b=l->offset; uint32_t line=l->line,col=l->column;
    advance_ascii(l);
    while(l->offset<l->source->length) {
        unsigned char c=peek(l,0);
        if(c==quote) { advance_ascii(l); t->kind=quote=='"'?DUAL_TOK_STRING:DUAL_TOK_CHARACTER; goto done; }
        if(c=='\n'||c=='\r') { ++l->errors; t->kind=DUAL_TOK_ERROR; goto done; }
        if(c=='\\') {
            advance_ascii(l);
            if(l->offset>=l->source->length) break;
            if(peek(l,0)=='u' && peek(l,1)=='{') {
                advance_ascii(l); advance_ascii(l);
                while(l->offset<l->source->length && peek(l,0)!='}') advance_ascii(l);
                if(peek(l,0)=='}') advance_ascii(l);
            } else advance_ascii(l);
        } else {
            uint32_t cp; size_t w;
            if(!dual_utf8_decode(l->source->bytes+l->offset,l->source->length-l->offset,&cp,&w)) {
                ++l->errors; ++l->offset; ++l->column;
                t->kind=DUAL_TOK_ERROR; goto done;
            }
            l->offset+=w; ++l->column;
        }
    }
    ++l->errors; t->kind=DUAL_TOK_ERROR;
done:
    t->span.offset=b; t->span.length=l->offset-b; t->line=line; t->column=col; return 1;
}
int dual_lexer_next(DualLexer *l, DualToken *t) {
    if(!l||!t||!l->source||(!l->source->bytes&&l->source->length)) return 0;
    while(l->offset<l->source->length) {
        unsigned char c=peek(l,0);
        if(c==' '||c=='\t') { advance_ascii(l); continue; }
        if(c=='\r'||c=='\n') {
            size_t b=l->offset; uint32_t ln=l->line,cl=l->column;
            advance_ascii(l); t->kind=DUAL_TOK_NEWLINE;
            t->span.offset=b;t->span.length=l->offset-b;t->line=ln;t->column=cl;return 1;
        }
        if(c=='/'&&peek(l,1)=='/') { while(l->offset<l->source->length&&peek(l,0)!='\n'&&peek(l,0)!='\r') advance_ascii(l); continue; }
        break;
    }
    if(l->offset>=l->source->length) {
        t->kind=DUAL_TOK_EOF;t->span.offset=l->offset;t->span.length=0;t->line=l->line;t->column=l->column;return 1;
    }
    {
        size_t b=l->offset; uint32_t ln=l->line,cl=l->column; unsigned char c=peek(l,0);
        if(c=='"'||c=='\'') return scan_quoted(l,t,c);
        if(ident_start(c)) {
            advance_ascii(l);
            while(l->offset<l->source->length&&ident_continue(peek(l,0))) advance_ascii(l);
            t->kind=DUAL_TOK_IDENTIFIER;
        } else if(c>='0'&&c<='9') {
            unsigned base=10; int bad=0, floating=0;
            if(c=='0'&&(peek(l,1)=='x'||peek(l,1)=='X'||peek(l,1)=='b'||peek(l,1)=='B'||peek(l,1)=='o'||peek(l,1)=='O')) {
                unsigned char p=peek(l,1); base=(p=='x'||p=='X')?16:(p=='b'||p=='B')?2:8;
                advance_ascii(l); advance_ascii(l);
                if(!digit_for(peek(l,0),base)) bad=1;
            }
            int prev_digit=0;
            while(l->offset<l->source->length) {
                unsigned char d=peek(l,0);
                if(d=='_') { if(!prev_digit||!digit_for(peek(l,1),base)) bad=1; prev_digit=0; advance_ascii(l); }
                else if(digit_for(d,base)) { prev_digit=1; advance_ascii(l); }
                else break;
            }
            if(!prev_digit) bad=1;
            if(base==10&&peek(l,0)=='.'&&peek(l,1)>='0'&&peek(l,1)<='9') {
                floating=1; advance_ascii(l); prev_digit=0;
                while(peek(l,0)>='0'&&peek(l,0)<='9') { prev_digit=1; advance_ascii(l); }
                if(!prev_digit) bad=1;
            }
            if(base==10&&(peek(l,0)=='e'||peek(l,0)=='E')) {
                floating=1; advance_ascii(l);
                if(peek(l,0)=='+'||peek(l,0)=='-') advance_ascii(l);
                prev_digit=0; while(peek(l,0)>='0'&&peek(l,0)<='9') { prev_digit=1; advance_ascii(l); }
                if(!prev_digit) bad=1;
            }
            if(ident_start(peek(l,0))) {
                while(ident_continue(peek(l,0))) advance_ascii(l);
                /* Suffix is retained lexically; semantic validation belongs to type checking. */
            }
            if(number_candidate(peek(l,0))) { bad=1; while(number_candidate(peek(l,0))) advance_ascii(l); }
            t->kind=bad?DUAL_TOK_ERROR:DUAL_TOK_NUMBER;
            if(bad) ++l->errors;
            (void)floating;
        } else if(c>=0x80) {
            uint32_t cp; size_t w;
            if(!dual_utf8_decode(l->source->bytes+l->offset,l->source->length-l->offset,&cp,&w)) {
                ++l->errors; advance_ascii(l); t->kind=DUAL_TOK_ERROR;
            } else {
                l->offset+=w; ++l->column; ++l->errors; t->kind=DUAL_TOK_ERROR;
            }
        } else if(is_op(c)) {
            advance_ascii(l);
            if((c==':'&&peek(l,0)=='=')||(c==':'&&peek(l,0)==':')||
               (c=='<'&&(peek(l,0)=='='||peek(l,0)=='<'||peek(l,0)=='-'))||
               (c=='>'&&(peek(l,0)=='='||peek(l,0)=='>'))||
               (c=='!'&&peek(l,0)=='=')||(c=='='&&(peek(l,0)=='='||peek(l,0)=='>'))||
               ((c=='-'||c=='<')&&peek(l,0)=='>')||(c=='&'&&peek(l,0)=='&')||(c=='|'&&peek(l,0)=='|')) advance_ascii(l);
            t->kind=DUAL_TOK_OPERATOR;
        } else if(is_punct(c)) {
            advance_ascii(l);
            if(c=='.'&&peek(l,0)=='.') { advance_ascii(l); if(peek(l,0)=='.') advance_ascii(l); }
            else if(c=='?'&&(peek(l,0)=='?'||peek(l,0)=='.')) advance_ascii(l);
            t->kind=DUAL_TOK_PUNCTUATION;
        }
        else { advance_ascii(l); ++l->errors; t->kind=DUAL_TOK_ERROR; }
        t->span.offset=b;t->span.length=l->offset-b;t->line=ln;t->column=cl;return 1;
    }
}
const char *dual_token_kind_name(DualTokenKind k) {
    switch(k) {
    case DUAL_TOK_EOF:return "eof"; case DUAL_TOK_IDENTIFIER:return "identifier";
    case DUAL_TOK_NUMBER:return "number"; case DUAL_TOK_STRING:return "string";
    case DUAL_TOK_CHARACTER:return "character"; case DUAL_TOK_NEWLINE:return "newline";
    case DUAL_TOK_OPERATOR:return "operator"; case DUAL_TOK_PUNCTUATION:return "punctuation";
    default:return "error";
    }
}

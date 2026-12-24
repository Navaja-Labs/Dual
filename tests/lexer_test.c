#include "lexer.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static size_t collect(const unsigned char *s,size_t n,DualToken *out,size_t cap,size_t *errors) {
    DualSource src; DualLexer lex; size_t count=0;
    dual_source_init(&src,"test.dual",s,n); dual_lexer_init(&lex,&src);
    while(count<cap && dual_lexer_next(&lex,&out[count])) {
        if(out[count++].kind==DUAL_TOK_EOF) break;
    }
    *errors=lex.errors; return count;
}
int main(void) {
    const unsigned char good[]={0xF0,0x9F,0x98,0x80};
    const unsigned char overlong[]={0xC0,0xAF};
    uint32_t cp=0; size_t width=0;
    assert(dual_utf8_decode(good,sizeof good,&cp,&width)&&cp==0x1f600&&width==4);
    assert(!dual_utf8_decode(overlong,sizeof overlong,&cp,&width));
    {
        const unsigned char src[]="task main()\r\n sea x := 0xCA_FE + 0b1010 * 1.25e-2f32 // comment\n print(x != 0)";
        DualToken t[64]; size_t errors=0,n=collect(src,sizeof src-1,t,64,&errors);
        assert(n>12 && t[0].kind==DUAL_TOK_IDENTIFIER);
        assert(t[0].span.offset==0 && t[0].span.length==4);
        assert(errors==0);
        { size_t i, numbers=0; for(i=0;i<n;i++) if(t[i].kind==DUAL_TOK_NUMBER) ++numbers; assert(numbers==3); }
    }
    {
        const unsigned char bad[]="0b102";
        DualToken t[8]; size_t errors=0,n=collect(bad,sizeof bad-1,t,8,&errors);
        assert(n>=2 && t[0].kind==DUAL_TOK_ERROR && errors==1);
    }
    {
        const unsigned char bad[]={0xC0,0xAF};
        DualToken t[8]; size_t errors=0,n=collect(bad,sizeof bad,t,8,&errors);
        assert(n>=2 && t[0].kind==DUAL_TOK_ERROR && errors==1);
    }
    puts("lexer tests: ok"); return 0;
}

#include "parser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int parse(const char *text,DualParser *p) {
    DualSource source;
    dual_source_init(&source,"parser_test.dual",(const unsigned char *)text,strlen(text));
    dual_parser_init(p,&source);
    return dual_parser_parse(p);
}
int main(void) {
    DualParser p;
    const char *valid_es="tarea main()\n    sea x := 2 + 3 * (4 - 1)\n    imprimir(x)\n";
    const char *valid_en="task main()\n    let x := 42\n    print(x != 0)\n";
    const char *valid_mix="tarea main()\n    let x := -7\n    imprimir((x + 9) >= 2)\n";
    const char *bad_missing="task main(\n";
    const char *bad_expr="task main()\n    let x := 2 +\n";
    const char *bad_stmt="task main()\n    if true\n";
    const char *bad_chain="task main()\n    let x := 1 < 2 < 3\n";
    assert(parse(valid_es,&p)); assert(p.ast.root>=0);
    assert(p.ast.node_count>=8);
    {
        int task=p.ast.nodes[p.ast.root].first_child;
        int let_node=p.ast.nodes[task].first_child;
        int name_node=p.ast.nodes[let_node].first_child;
        int expression=p.ast.nodes[name_node].next_sibling;
        int right=p.ast.nodes[expression].first_child;
        int product=p.ast.nodes[right].next_sibling;
        assert(p.ast.nodes[expression].kind==DUAL_AST_BINARY);
        assert(strcmp(p.ast.nodes[expression].op,"+")==0);
        assert(p.ast.nodes[product].kind==DUAL_AST_BINARY);
        assert(strcmp(p.ast.nodes[product].op,"*")==0);
    }
    assert(parse(valid_en,&p));
    assert(parse(valid_mix,&p));
    assert(!parse(bad_missing,&p));
    assert(!parse(bad_expr,&p));
    assert(!parse(bad_stmt,&p));
    assert(!parse(bad_chain,&p));
    puts("parser tests: ok");
    return 0;
}

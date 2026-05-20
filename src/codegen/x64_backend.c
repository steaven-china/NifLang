/* x64 backend vFixed — all 3 bugs fixed */
#include "niflang/core.h"
#include "niflang/ast.h"
#include "niflang/codegen.h"
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>

static FILE*out;static int lbl;static char**strs;static int nstrs;
static void S(const char*s){strs=realloc(strs,(nstrs+1)*sizeof(char*));size_t l=strlen(s);strs[nstrs]=malloc(l+1);memcpy(strs[nstrs],s,l+1);nstrs++;}
static int L(void){return++lbl;}
static void E(const char*fmt,...){va_list ap;va_start(ap,fmt);vfprintf(out,fmt,ap);va_end(ap);}

typedef struct{const char*name;int off;bool fl;int xr,gr;}Var;
static Var*vars;static int nv,frame;
static int vo(const char*n,bool f){for(int i=0;i<nv;i++)if(!strcmp(vars[i].name,n)){if(f)vars[i].fl=1;return vars[i].off;}vars=realloc(vars,(nv+1)*sizeof(Var));frame+=8;int o=-16-frame;vars[nv++]=(Var){n,o,f,-1,-1};return o;}
static Var*vg(const char*n){for(int i=0;i<nv;i++)if(!strcmp(vars[i].name,n))return&vars[i];return NULL;}
static bool vf(const char*n){Var*v=vg(n);return v&&v->fl;}
static const char**fields;static int nf;
static bool ef(NifExpr*e){if(!e)return 0;switch(e->kind){case EXPR_FLOAT:return 1;case EXPR_BINARY:return ef(e->binary.lhs)||ef(e->binary.rhs);case EXPR_IDENT:if(nf>0&&fields){for(int i=0;i<nf;i++)if(!strcmp(e->ident,fields[i]))return 1;}return vf(e->ident);case EXPR_FIELD:return 1;case EXPR_UNARY:return ef(e->unary.operand);case EXPR_METHOD:return 1;case EXPR_CALL:{if(e->call.callee->kind==EXPR_IDENT){const char*n=e->call.callee->ident;if(!strcmp(n,"sqrt")||!strcmp(n,"sin")||!strcmp(n,"cos"))return 1;}return 0;}default:return 0;}}
static const char*gpn(int r){return((const char*[]){"r12","r13","r14","r15"})[r];}

/* GP alloc: scan all vars, pick free r12-r15 */
static int ga(const char*n){
    Var*v=vg(n);if(v&&v->gr>=0)return v->gr;
    bool used[4]={0};
    for(int i=0;i<nv;i++)if(vars[i].gr>=0&&strcmp(vars[i].name,n))used[vars[i].gr]=1;
    int r=0;while(r<4&&used[r])r++;if(r==4)r=0;
    for(int i=0;i<nv;i++)if(vars[i].gr==r){if(!vars[i].fl)E("    mov [rbp%d],%s\n",vars[i].off,gpn(r));vars[i].gr=-1;}
    v=vg(n);if(v)v->gr=r;return r;
}
/* XMM alloc: scan vars 0-7 (reserved for variables, 8-15 for temps) */
static int xa(const char*n){
    Var*v=vg(n);if(v&&v->xr>=0)return v->xr;
    bool used[4]={0};
    for(int i=0;i<nv;i++)if(vars[i].xr>=0&&vars[i].xr>=8&&vars[i].xr<12)used[vars[i].xr-8]=1;  /* xmm8-xmm15 → indices 0-7 */
    int r=0;while(r<4&&used[r])r++;if(r==4)r=0;
    r+=8;  /* map back to xmm8-xmm15 */
    for(int i=0;i<nv;i++)if(vars[i].xr==r){if(vars[i].fl)E("    movsd [rbp%d],xmm%d\n",vars[i].off,r);vars[i].xr=-1;}
    v=vg(n);if(v)v->xr=r;return r;
}
static int xmm_sp = 0;
static void flush(void){for(int i=0;i<nv;i++){if(vars[i].xr>=0&&vars[i].fl)E("    movsd [rbp%d],xmm%d\n",vars[i].off,vars[i].xr);if(vars[i].gr>=0&&!vars[i].fl)E("    mov [rbp%d],%s\n",vars[i].off,gpn(vars[i].gr));vars[i].xr=vars[i].gr=-1;}xmm_sp=0;}


static void emit_expr(NifExpr*,NifCodegen*);
static void emit_stmt(NifStmt*,NifCodegen*);

static void emit_expr(NifExpr*e,NifCodegen*cg){
    (void)cg;if(!e){E("    xor rax, rax\n");return;}
    switch(e->kind){
    case EXPR_INT:E("    mov rax, %"PRIu64"\n",e->i64);break;
    case EXPR_FLOAT:{uint64_t b;memcpy(&b,&e->f64,8);E("    mov rax, 0x%llx\n",(unsigned long long)b);}break;
    case EXPR_STRING:S(e->str);E("    lea rax, [rip + .str%d]\n",nstrs);break;
    case EXPR_IDENT:{
        /* Check if this is a struct field (inside impl method) */
        if(nf>0&&fields){for(int i=0;i<nf;i++)if(!strcmp(e->ident,fields[i])){E("    mov rax, [rbp-8]  # self\n    mov rax, [rax + %d]  # .%s\n",i*8,e->ident);return;}}
        Var*v=vg(e->ident);
        if(v&&v->fl&&v->xr>=0)E("    movq rax, xmm%d\n",v->xr);
        else if(v&&!v->fl&&v->gr>=0)E("    mov rax, %s\n",gpn(v->gr));
        else E("    mov rax, [rbp%d]\n",vo(e->ident,0));
        break;}
    case EXPR_BINARY:{
        bool fl=ef(e->binary.lhs)||ef(e->binary.rhs);
        if(fl){
            bool simple = (e->binary.lhs->kind==EXPR_IDENT||e->binary.lhs->kind==EXPR_FLOAT) && (e->binary.rhs->kind==EXPR_IDENT||e->binary.rhs->kind==EXPR_FLOAT||e->binary.rhs->kind==EXPR_INT);
            if(simple){
                /* Fast path: load directly, no push/pop */
                if(e->binary.lhs->kind==EXPR_IDENT){
                    Var*v=vg(e->binary.lhs->ident);
                    if(v&&!v->fl&&v->gr>=0)E("    mov rax, %s\n",gpn(v->gr));
                    else E("    mov rax, [rbp%d]\n",vo(e->binary.lhs->ident,0));
                }else emit_expr(e->binary.lhs,cg);
                E("    movq xmm0, rax\n");
                if(e->binary.rhs->kind==EXPR_IDENT){
                    Var*v=vg(e->binary.rhs->ident);
                    if(v&&!v->fl&&v->gr>=0)E("    mov rax, %s\n",gpn(v->gr));
                    else E("    mov rax, [rbp%d]\n",vo(e->binary.rhs->ident,0));
                }else if(e->binary.rhs->kind==EXPR_INT)E("    mov rax, %"PRIu64"\n",e->binary.rhs->i64);
                else emit_expr(e->binary.rhs,cg);
                if(!ef(e->binary.rhs))E("    cvtsi2sd xmm1, rax\n");else E("    movq xmm1, rax\n");
                switch(e->op){case TOK_PLUS:E("    addsd xmm0, xmm1\n");break;case TOK_MINUS:E("    subsd xmm0, xmm1\n");break;case TOK_STAR:E("    mulsd xmm0, xmm1\n");break;case TOK_SLASH:E("    divsd xmm0, xmm1\n");break;default:break;}
                E("    movq rax, xmm0\n");
            }else{
            /* RHS→xmm_tmp, LHS→xmm0, operate (no push/pop!) */
            int tmp = 12 + (xmm_sp++);
            emit_expr(e->binary.rhs,cg);
            if(!ef(e->binary.rhs))E("    cvtsi2sd xmm%d, rax\n",tmp);else E("    movq xmm%d, rax\n",tmp);
            emit_expr(e->binary.lhs,cg);
            if(!ef(e->binary.lhs))E("    cvtsi2sd xmm0, rax\n");else E("    movq xmm0, rax\n");
            xmm_sp--;
            if(e->op==TOK_EQEQ||e->op==TOK_NOTEQ||e->op==TOK_LT||e->op==TOK_GT||e->op==TOK_LTEQ||e->op==TOK_GTEQ){
                E("    comisd xmm0, xmm%d\n",tmp);
                switch(e->op){case TOK_EQEQ:E("    sete al\n");break;case TOK_NOTEQ:E("    setne al\n");break;case TOK_LT:E("    setb al\n");break;case TOK_GT:E("    seta al\n");break;case TOK_LTEQ:E("    setbe al\n");break;case TOK_GTEQ:E("    setae al\n");break;default:break;}
                E("    movzx rax, al\n");
            }else{
                switch(e->op){case TOK_PLUS:E("    addsd xmm0, xmm%d\n",tmp);break;case TOK_MINUS:E("    subsd xmm0, xmm%d\n",tmp);break;case TOK_STAR:E("    mulsd xmm0, xmm%d\n",tmp);break;case TOK_SLASH:E("    divsd xmm0, xmm%d\n",tmp);break;default:break;}
                E("    movq rax, xmm0\n");
            }
            }
        }else{
            /* Integer: simple path for IDENT/INT operands */
            if((e->binary.lhs->kind==EXPR_IDENT||e->binary.lhs->kind==EXPR_INT)&&(e->binary.rhs->kind==EXPR_IDENT||e->binary.rhs->kind==EXPR_INT)){
                emit_expr(e->binary.rhs,cg);E("    mov rbx, rax\n");emit_expr(e->binary.lhs,cg);
            switch(e->op){case TOK_PLUS:E("    add rax, rbx\n");break;case TOK_MINUS:E("    sub rax, rbx\n");break;case TOK_STAR:E("    imul rax, rbx\n");break;case TOK_SLASH:E("    cqo\n    idiv rbx\n");break;
            case TOK_EQEQ:E("    cmp rax, rbx\n    sete al\n    movzx rax, al\n");break;case TOK_NOTEQ:E("    cmp rax, rbx\n    setne al\n    movzx rax, al\n");break;
            case TOK_LT:E("    cmp rax, rbx\n    setl al\n    movzx rax, al\n");break;case TOK_GT:E("    cmp rax, rbx\n    setg al\n    movzx rax, al\n");break;
            case TOK_LTEQ:E("    cmp rax, rbx\n    setle al\n    movzx rax, al\n");break;case TOK_GTEQ:E("    cmp rax, rbx\n    setge al\n    movzx rax, al\n");break;
            default:break;}
            }else{
            emit_expr(e->binary.rhs,cg);E("    push rax\n");emit_expr(e->binary.lhs,cg);E("    pop rbx\n");
            switch(e->op){case TOK_PLUS:E("    add rax, rbx\n");break;case TOK_MINUS:E("    sub rax, rbx\n");break;case TOK_STAR:E("    imul rax, rbx\n");break;case TOK_SLASH:E("    cqo\n    idiv rbx\n");break;
            case TOK_EQEQ:E("    cmp rax, rbx\n    sete al\n    movzx rax, al\n");break;case TOK_NOTEQ:E("    cmp rax, rbx\n    setne al\n    movzx rax, al\n");break;
            case TOK_LT:E("    cmp rax, rbx\n    setl al\n    movzx rax, al\n");break;case TOK_GT:E("    cmp rax, rbx\n    setg al\n    movzx rax, al\n");break;
            case TOK_LTEQ:E("    cmp rax, rbx\n    setle al\n    movzx rax, al\n");break;case TOK_GTEQ:E("    cmp rax, rbx\n    setge al\n    movzx rax, al\n");break;
            default:break;}
            }
        }
        E("    # BIN_EXIT sp=%d\n", xmm_sp);
        break;}
    case EXPR_UNARY:
        emit_expr(e->unary.operand,cg);
        /* BUGFIX: float negation uses XOR sign bit, NOT neg rax */
        if(e->op==TOK_MINUS&&ef(e->unary.operand)){
            E("    movq xmm0, rax\n    mov rax, 0x8000000000000000\n    movq xmm1, rax\n    xorpd xmm0, xmm1\n    movq rax, xmm0\n");
        }else if(e->op==TOK_MINUS)E("    neg rax\n");
        break;
    case EXPR_CALL:{const char*nm=e->call.callee->kind==EXPR_IDENT?e->call.callee->ident:0;
        if(nm&&!strcmp(nm,"printf")){flush();
            int na = e->call.arg_count;
            /* Evaluate all args first, saving results on stack */
            for(int i=na-1;i>=0;i--){emit_expr(e->call.args[i],cg);E("    push rax\n");}
            /* Pop into correct registers: fmt→rdi, then ints→rsi,rdx, floats→xmm */
            if(na>=1){E("    pop rdi\n");}  /* fmt */
            int xi=0, gi=0;
            const char* gr[]={"rsi","rdx","rcx","r8","r9"};
            for(int i=1;i<na;i++){
                if(ef(e->call.args[i])){E("    pop rax\n    movq xmm%d, rax\n", xi++);}
                else if(gi<5){E("    pop %s\n", gr[gi++]);}
                else{E("    pop rax\n");} /* extra args stay on stack */
            }
            if(xi>0)E("    mov eax, %d\n", xi); else E("    xor rax, rax\n");
            E("    call printf\n");
        }
        else if(nm){flush();
            int na=e->call.arg_count;
            /* Push all args R→L */
            for(int i=na-1;i>=0;i--){emit_expr(e->call.args[i],cg);E("    push rax\n");}
            /* Pop into correct registers: floats→xmm, ints→rdi,rsi,... */
            const char* gr[]={"rdi","rsi","rdx","rcx","r8","r9"};
            int xi=0, gi=0;
            for(int i=0;i<na;i++){
                if(ef(e->call.args[i])){E("    pop rax\n    movq xmm%d, rax\n", xi++);}
                else if(gi<6){E("    pop %s\n", gr[gi++]);}
                else{E("    pop rax\n");}
            }
            if(xi>0)E("    mov eax, %d\n", xi);else E("    xor rax, rax\n");
            E("    call %s\n",nm);
            if(xi>0)E("    movq rax, xmm0  # float return → rax\n");}break;}
    case EXPR_METHOD:{flush();for(int i=e->method.arg_count-1;i>=0;i--){emit_expr(e->method.args[i],cg);E("    push rax\n");}emit_expr(e->method.base,cg);E("    push rax\n");int n=1+e->method.arg_count;if(n>=1)E("    pop rdi\n");if(n>=2)E("    pop rsi\n");if(n>=3)E("    pop rdx\n");E("    xor rax, rax\n    call _nif_%s\n",e->method.method);break;}
    case EXPR_FIELD:{emit_expr(e->field.base,cg);for(int i=0;i<nf;i++)if(!strcmp(e->field.field,fields[i]))E("    mov rax, [rax + %d]\n",i*8);break;}
    case EXPR_STRUCT_LIT:{int sz=e->struct_lit.field_count*8;sz=(sz+15)&~15;E("    sub rsp, %d\n",sz);for(int i=0;i<e->struct_lit.field_count;i++){emit_expr(e->struct_lit.fields[i].val,cg);E("    mov [rsp + %d], rax\n",i*8);}E("    mov rax, rsp\n");break;}
    default:E("    xor rax, rax\n");break;}
}

static void emit_stmt(NifStmt*s,NifCodegen*cg){
    if(!s)return;
    switch(s->kind){
    case STMT_BLOCK:for(int i=0;i<s->block.count;i++)emit_stmt(s->block.stmts[i],cg);break;
    case STMT_RETURN:if(s->ret.value)emit_expr(s->ret.value,cg);E("    leave\n    ret\n");break;
    case STMT_VAR:{
        bool is_float = (s->var.type && s->var.type->kind==TYPE_F64)||(!s->var.type&&ef(s->var.init));
        if(s->var.init)emit_expr(s->var.init,cg);else E("    xor rax, rax\n");
        E("    mov [rbp%d], rax\n",vo(s->var.name,is_float));
        /* If init is float but var is int, convert */
        if(s->var.init&&ef(s->var.init)&&!is_float)E("    cvttsd2si rax, xmm0\n    mov [rbp%d], rax\n",vo(s->var.name,0));
        else if(s->var.init&&!is_float){int r=ga(s->var.name);E("    mov %s, rax\n",gpn(r));}
        else if(s->var.init&&is_float){int r=xa(s->var.name);E("    movq xmm%d, rax\n",r);}
        break;}
    case STMT_ASSIGN:emit_expr(s->assign.rhs,cg);if(s->assign.lhs->kind==EXPR_IDENT){E("    mov [rbp%d], rax\n",vo(s->assign.lhs->ident,ef(s->assign.rhs)));if(ef(s->assign.rhs)&&s->assign.lhs->kind==EXPR_IDENT&&!vf(s->assign.lhs->ident)){E("    cvttsd2si rax, xmm0\n    mov [rbp%d], rax\n",vo(s->assign.lhs->ident,0));}else if(!ef(s->assign.rhs)){int r=ga(s->assign.lhs->ident);E("    mov %s, rax\n",gpn(r));}else{int r=xa(s->assign.lhs->ident);E("    movq xmm%d, rax\n",r);}}break;
    case STMT_EXPR:emit_expr(s->expr.expr,cg);break;
    case STMT_IF:{int le=L(),lx=L();emit_expr(s->if_stmt.cond,cg);E("    test rax, rax\n    jz .L%d\n",le);emit_stmt(s->if_stmt.then_body,cg);if(s->if_stmt.else_body)E("    jmp .L%d\n",lx);E(".L%d:\n",le);if(s->if_stmt.else_body){emit_stmt(s->if_stmt.else_body,cg);E(".L%d:\n",lx);}break;}
    case STMT_WHILE:{int ls=L(),le=L();E(".L%d:\n",ls);emit_expr(s->while_stmt.cond,cg);E("    test rax, rax\n    jz .L%d\n",le);emit_stmt(s->while_stmt.body,cg);E("    jmp .L%d\n",ls);E(".L%d:\n",le);break;}
    default:break;}
}

static void emit_fn(NifDecl*d,NifCodegen*cg){
    if(!d->fn.body)return;nv=0;frame=0;bool m=!strcmp(d->fn.name,"main");const char*nm=m?"main":d->fn.name;static char b[256];
    if(!m&&d->fn.param_count>0&&d->fn.params[0].name&&!strcmp(d->fn.params[0].name,"self")){snprintf(b,sizeof(b),"_nif_%s",nm);nm=b;}
    E(".global %s\n%s:\n    push rbp\n    mov rbp, rsp\n    sub rsp, 256\n",nm,nm);
    for(int i=0;i<d->fn.param_count;i++){vars=realloc(vars,(nv+1)*sizeof(Var));vars[nv++]=(Var){d->fn.params[i].name,-8-i*8,0,-1,-1};const char*rs[]={"rdi","rsi","rdx","rcx","r8","r9"};if(i<6)E("    mov [rbp%d], %s\n",-8-i*8,rs[i]);}
    emit_stmt(d->fn.body,cg);flush();
    if(m)E("    leave\n    ret\n");else E("    leave\n    ret\n");
}

void nif_codegen_x64_init(NifCodegen*cg,NifArena*a,NifIntern*in,NifErrorList*er){memset(cg,0,sizeof(*cg));cg->arena=a;cg->intern=in;cg->errors=er;}
void nif_codegen_x64_emit(NifCodegen*cg,NifModule*m,FILE*o){
    out=o;lbl=0;nstrs=0;strs=NULL;
    E("# Niflang -> x64\n.intel_syntax noprefix\n.section .text\n\n");
    for(NifDecl*d=m->decls;d;d=d->next){
        if(d->kind==DECL_EXTERN)continue;
        if(d->kind==DECL_IMPL){if(d->impl.target_type&&d->impl.target_type->kind==TYPE_NAMED)for(NifDecl*s=m->decls;s;s=s->next)if(s->kind==DECL_STRUCT&&!strcmp(s->struct_decl.name,d->impl.target_type->name)){nf=s->struct_decl.field_count;fields=malloc(nf*sizeof(char*));for(int i=0;i<nf;i++)fields[i]=s->struct_decl.fields[i].name;break;}for(NifDecl*m2=d->impl.methods;m2;m2=m2->next)emit_fn(m2,cg);free(fields);fields=NULL;nf=0;}
        if(d->kind==DECL_FN)emit_fn(d,cg);
    }
    if(nstrs){E(".section .rodata\n");for(int i=0;i<nstrs;i++){E(".str%d: .asciz \"",i+1);for(const char*s=strs[i];*s;s++){if(*s=='\n')E("\\n");else if(*s=='"')E("\\\"");else if(*s=='\\')E("\\\\");else putc(*s,out);}E("\"\n");free(strs[i]);}free(strs);E(".section .text\n");}
    free(vars);vars=NULL;nv=0;
}

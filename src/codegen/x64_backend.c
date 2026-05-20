/* x64 backend v0.6.1 — symbol-table driven */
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

/* Function symbol table */
typedef struct{const char*name;const char*mangled;bool is_extern;bool is_vararg;bool returns_float;}FnInfo;
static FnInfo*fns;static int nfn;
static void fn_add(const char*n,bool ext,bool vararg,bool rfloat){
    fns=realloc(fns,(nfn+1)*sizeof(FnInfo));FnInfo*f=&fns[nfn];f->name=n;
    f->is_extern=ext;f->is_vararg=vararg;f->returns_float=rfloat;
    char buf[256];bool is_main=!strcmp(n,"main");snprintf(buf,sizeof(buf),"%s%s",(ext||is_main)?"":"_nif_",n);size_t l=strlen(buf)+1;char*c=malloc(l);memcpy(c,buf,l);f->mangled=c;nfn++;
}
static FnInfo*fn_lookup(const char*n){for(int i=0;i<nfn;i++)if(!strcmp(fns[i].name,n))return&fns[i];return NULL;}
static bool is_float_expr(NifExpr*e);

/* Variable tracking */
typedef struct{const char*name;int off;bool fl;int xr,gr;}Var;
static Var*vars;static int nv,frame;
static int vo(const char*n,bool f){for(int i=0;i<nv;i++)if(!strcmp(vars[i].name,n)){if(f)vars[i].fl=1;return vars[i].off;}vars=realloc(vars,(nv+1)*sizeof(Var));frame+=8;int o=-16-frame;vars[nv++]=(Var){n,o,f,-1,-1};return o;}
static Var*vg(const char*n){for(int i=0;i<nv;i++)if(!strcmp(vars[i].name,n))return&vars[i];return NULL;}
static bool vf(const char*n){Var*v=vg(n);return v&&v->fl;}
static const char**fields;static int nf;
static bool is_float_expr(NifExpr*e){if(!e)return 0;switch(e->kind){case EXPR_FLOAT:return 1;case EXPR_BINARY:return is_float_expr(e->binary.lhs)||is_float_expr(e->binary.rhs);case EXPR_IDENT:if(nf>0&&fields){for(int i=0;i<nf;i++)if(!strcmp(e->ident,fields[i]))return 1;}return vf(e->ident);case EXPR_FIELD:return 1;case EXPR_UNARY:return is_float_expr(e->unary.operand);case EXPR_METHOD:{FnInfo*f=fn_lookup(e->method.method);return f?f->returns_float:0;}case EXPR_CALL:{if(e->call.callee->kind==EXPR_IDENT){FnInfo*f=fn_lookup(e->call.callee->ident);return f?f->returns_float:0;}return 0;}default:return 0;}}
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
        bool fl=is_float_expr(e->binary.lhs)||is_float_expr(e->binary.rhs);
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
                if(!is_float_expr(e->binary.rhs))E("    cvtsi2sd xmm1, rax\n");else E("    movq xmm1, rax\n");
                switch(e->op){case TOK_PLUS:E("    addsd xmm0, xmm1\n");break;case TOK_MINUS:E("    subsd xmm0, xmm1\n");break;case TOK_STAR:E("    mulsd xmm0, xmm1\n");break;case TOK_SLASH:E("    divsd xmm0, xmm1\n");break;default:break;}
                E("    movq rax, xmm0\n");
            }else{
            /* RHS→xmm_tmp, LHS→xmm0, operate (no push/pop!) */
            int tmp = 12 + (xmm_sp++);
            emit_expr(e->binary.rhs,cg);
            if(!is_float_expr(e->binary.rhs))E("    cvtsi2sd xmm%d, rax\n",tmp);else E("    movq xmm%d, rax\n",tmp);
            emit_expr(e->binary.lhs,cg);
            if(!is_float_expr(e->binary.lhs))E("    cvtsi2sd xmm0, rax\n");else E("    movq xmm0, rax\n");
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
        if(e->op==TOK_MINUS&&is_float_expr(e->unary.operand)){
            E("    movq xmm0, rax\n    mov rax, 0x8000000000000000\n    movq xmm1, rax\n    xorpd xmm0, xmm1\n    movq rax, xmm0\n");
        }else if(e->op==TOK_MINUS)E("    neg rax\n");
        break;
    case EXPR_CALL:{const char*nm=e->call.callee->kind==EXPR_IDENT?e->call.callee->ident:0;
        FnInfo*fn=nm?fn_lookup(nm):NULL;
        if(nm&&fn&&fn->is_vararg){flush();  /* printf et al */
            int na = e->call.arg_count;
            /* Evaluate all args first, saving results on stack */
            for(int i=na-1;i>=0;i--){emit_expr(e->call.args[i],cg);E("    push rax\n");}
            /* Pop into correct registers: fmt→rdi, then ints→rsi,rdx, floats→xmm */
            if(na>=1){E("    pop rdi\n");}  /* fmt */
            int xi=0, gi=0;
            const char* gr[]={"rsi","rdx","rcx","r8","r9"};
            for(int i=1;i<na;i++){
                if(is_float_expr(e->call.args[i])){E("    pop rax\n    movq xmm%d, rax\n", xi++);}
                else if(gi<5){E("    pop %s\n", gr[gi++]);}
                else{E("    pop rax\n");} /* extra args stay on stack */
            }
            if(xi>0)E("    mov eax, %d\n", xi); else E("    xor rax, rax\n");
            E("    call printf\n");
        }
        else if(nm&&fn){flush();
            int na=e->call.arg_count;
            /* Push all args R→L */
            for(int i=na-1;i>=0;i--){emit_expr(e->call.args[i],cg);E("    push rax\n");}
            /* Pop into correct registers: floats→xmm, ints→rdi,rsi,... */
            const char* gr[]={"rdi","rsi","rdx","rcx","r8","r9"};
            int xi=0, gi=0;
            for(int i=0;i<na;i++){
                if(is_float_expr(e->call.args[i])){E("    pop rax\n    movq xmm%d, rax\n", xi++);}
                else if(gi<6){E("    pop %s\n", gr[gi++]);}
                else{E("    pop rax\n");}
            }
            if(xi>0)E("    mov eax, %d\n", xi);else E("    xor rax, rax\n");
            E("    call %s\n",fn->mangled);
            if(fn->returns_float)E("    movq rax, xmm0  # float return → rax\n");}break;}
    case EXPR_METHOD:{flush();for(int i=e->method.arg_count-1;i>=0;i--){emit_expr(e->method.args[i],cg);E("    push rax\n");}emit_expr(e->method.base,cg);E("    push rax\n");int n=1+e->method.arg_count;if(n>=1)E("    pop rdi\n");if(n>=2)E("    pop rsi\n");if(n>=3)E("    pop rdx\n");FnInfo*f=fn_lookup(e->method.method);const char*nm=f?f->mangled:e->method.method;E("    xor rax, rax\n    call %s\n",nm);if(f&&f->returns_float)E("    movq rax, xmm0\n");break;}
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
        bool is_float = (s->var.type && s->var.type->kind==TYPE_F64)||(!s->var.type&&is_float_expr(s->var.init));
        if(s->var.init)emit_expr(s->var.init,cg);else E("    xor rax, rax\n");
        E("    mov [rbp%d], rax\n",vo(s->var.name,is_float));
        /* If init is float but var is int, convert */
        if(s->var.init&&is_float_expr(s->var.init)&&!is_float)E("    cvttsd2si rax, xmm0\n    mov [rbp%d], rax\n",vo(s->var.name,0));
        else if(s->var.init&&!is_float){int r=ga(s->var.name);E("    mov %s, rax\n",gpn(r));}
        else if(s->var.init&&is_float){int r=xa(s->var.name);E("    movq xmm%d, rax\n",r);}
        break;}
    case STMT_ASSIGN:emit_expr(s->assign.rhs,cg);if(s->assign.lhs->kind==EXPR_IDENT){E("    mov [rbp%d], rax\n",vo(s->assign.lhs->ident,is_float_expr(s->assign.rhs)));if(is_float_expr(s->assign.rhs)&&s->assign.lhs->kind==EXPR_IDENT&&!vf(s->assign.lhs->ident)){E("    cvttsd2si rax, xmm0\n    mov [rbp%d], rax\n",vo(s->assign.lhs->ident,0));}else if(!is_float_expr(s->assign.rhs)){int r=ga(s->assign.lhs->ident);E("    mov %s, rax\n",gpn(r));}else{int r=xa(s->assign.lhs->ident);E("    movq xmm%d, rax\n",r);}}break;
    case STMT_EXPR:emit_expr(s->expr.expr,cg);break;
    case STMT_IF:{int le=L(),lx=L();emit_expr(s->if_stmt.cond,cg);E("    test rax, rax\n    jz .L%d\n",le);emit_stmt(s->if_stmt.then_body,cg);if(s->if_stmt.else_body)E("    jmp .L%d\n",lx);E(".L%d:\n",le);if(s->if_stmt.else_body){emit_stmt(s->if_stmt.else_body,cg);E(".L%d:\n",lx);}break;}
    case STMT_WHILE:{int ls=L(),le=L();E(".L%d:\n",ls);emit_expr(s->while_stmt.cond,cg);E("    test rax, rax\n    jz .L%d\n",le);emit_stmt(s->while_stmt.body,cg);E("    jmp .L%d\n",ls);E(".L%d:\n",le);break;}
    default:break;}
}

static void emit_fn(NifDecl*d,NifCodegen*cg){
    if(!d->fn.body)return;
    nv=0;frame=0;
    FnInfo*f=fn_lookup(d->fn.name);
    const char*nm=f?f->mangled:d->fn.name;
    E(".global %s\n%s:\n    push rbp\n    mov rbp, rsp\n    sub rsp, 256\n",nm,nm);
    for(int i=0;i<d->fn.param_count;i++){
        vars=realloc(vars,(nv+1)*sizeof(Var));
        bool is_fl=d->fn.params[i].type&&(d->fn.params[i].type->kind==TYPE_F64||d->fn.params[i].type->kind==TYPE_F32);
        vars[nv++]=(Var){d->fn.params[i].name,-8-i*8,is_fl,-1,-1};
        const char*rs[]={"rdi","rsi","rdx","rcx","r8","r9"};
        static int gpi=0,xmmi=0;
        if(is_fl&&xmmi<8){E("    movq [rbp%d], xmm%d\n",-8-i*8,xmmi++);}
        else if(gpi<6){E("    mov [rbp%d], %s\n",-8-i*8,rs[gpi++]);}
    }
    emit_stmt(d->fn.body,cg);flush();
    FnInfo*fi=fn_lookup(d->fn.name);
    if(fi&&fi->returns_float)E("    movq xmm0, rax\n");
    E("    leave\n    ret\n");
}

void nif_codegen_x64_init(NifCodegen*cg,NifArena*a,NifIntern*in,NifErrorList*er){memset(cg,0,sizeof(*cg));cg->arena=a;cg->intern=in;cg->errors=er;}
void nif_codegen_x64_emit(NifCodegen*cg,NifModule*m,FILE*o){
    out=o;lbl=0;nstrs=0;strs=NULL;fns=NULL;nfn=0;
    
    /* Pass 1: build function symbol table */
    for(NifDecl*d=m->decls;d;d=d->next){
        if(d->kind==DECL_EXTERN){
            const char*n=d->fn.name;
            bool rfloat=d->fn.ret_type&&d->fn.ret_type->kind==TYPE_F64;
            bool vararg=0;for(int i=0;i<d->fn.param_count;i++)if(!strcmp(d->fn.params[i].name,"..."))vararg=1;
            fn_add(n,true,vararg,rfloat);
        }
        if(d->kind==DECL_FN){
            const char*n=d->fn.name;
            bool rfloat=d->fn.ret_type&&d->fn.ret_type->kind==TYPE_F64;
            fn_add(n,false,false,rfloat);
        }
        if(d->kind==DECL_IMPL){
            for(NifDecl*m2=d->impl.methods;m2;m2=m2->next){
                const char*n=m2->fn.name;
                bool rfloat=m2->fn.ret_type&&m2->fn.ret_type->kind==TYPE_F64;
                fn_add(n,false,false,rfloat);
            }
        }
    }
    
    /* Pass 2: emit code */
    E("# Niflang -> x64\n.intel_syntax noprefix\n.section .text\n\n");
    for(NifDecl*d=m->decls;d;d=d->next){
        if(d->kind==DECL_EXTERN)continue;
        if(d->kind==DECL_IMPL){if(d->impl.target_type&&d->impl.target_type->kind==TYPE_NAMED)for(NifDecl*s=m->decls;s;s=s->next)if(s->kind==DECL_STRUCT&&!strcmp(s->struct_decl.name,d->impl.target_type->name)){nf=s->struct_decl.field_count;fields=malloc(nf*sizeof(char*));for(int i=0;i<nf;i++)fields[i]=s->struct_decl.fields[i].name;break;}for(NifDecl*m2=d->impl.methods;m2;m2=m2->next)emit_fn(m2,cg);free(fields);fields=NULL;nf=0;}
        if(d->kind==DECL_FN)emit_fn(d,cg);
    }
    if(nstrs){E(".section .rodata\n");for(int i=0;i<nstrs;i++){E(".str%d: .asciz \"",i+1);for(const char*s=strs[i];*s;s++){if(*s=='\n')E("\\n");else if(*s=='"')E("\\\"");else if(*s=='\\')E("\\\\");else putc(*s,out);}E("\"\n");free(strs[i]);}free(strs);E(".section .text\n");}
    for(int i=0;i<nfn;i++)free((void*)fns[i].mangled);
    free(fns);fns=NULL;nfn=0;
    free(vars);vars=NULL;nv=0;
}

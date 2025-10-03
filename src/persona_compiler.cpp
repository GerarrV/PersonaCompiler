// Standard headers (portable; avoid <bits/stdc++.h>)
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
using namespace std;

// PersonaLang -> C code generator
// CLI: persona_compiler <input.plang> -o <output.c>

// ========== Lexer ==========

enum class TokenType {
    End,
    Identifier,
    Number,
    String,
    True,
    False,
    KwPersona,
    KwTV,
    KwShadow,
    KwJunes,
    KwArcana,
    KwAdachi,
    LParen, RParen,
    LBrace, RBrace,
    Comma, Semicolon,
    Assign, // =
    Plus, Minus, Star, Slash, Percent,
    AndAnd, OrOr, Not,
    Equal, NotEqual, Less, LessEq, Greater, GreaterEq,
};

struct Token {
    TokenType type;
    string lexeme;
    int line;
    int col;
};

struct Lexer {
    string src; size_t i=0; int line=1, col=1;
    Lexer(const string& s):src(s){}

    bool isAtEnd() const { return i>=src.size(); }
    char peek() const { return isAtEnd()? '\0' : src[i]; }
    char peek2() const { return (i+1<src.size())? src[i+1] : '\0'; }
    char advance(){ char c=peek(); if(!isAtEnd()){ i++; if(c=='\n'){line++; col=1;} else col++; } return c; }

    static bool isIdentStart(char c){ return isalpha((unsigned char)c) || c=='_'; }
    static bool isIdentChar(char c){ return isalnum((unsigned char)c) || c=='_'; }

    void skipWhitespace(){
        while(!isAtEnd()){
            char c=peek();
            if(isspace((unsigned char)c)){ advance(); continue; }
            if(c=='/' && peek2()=='/'){
                while(!isAtEnd() && peek()!='\n') advance();
                continue;
            }
            break;
        }
    }

    Token make(TokenType t, const string& lx){ return Token{t,lx,line,col}; }

    Token stringLiteral(){
        int startLine=line, startCol=col;
        string val; advance(); // opening quote
        while(!isAtEnd() && peek()!='"'){
            char c=advance();
            if(c=='\\'){
                char n=advance();
                if(n=='n') val+='\n';
                else if(n=='t') val+='\t';
                else val+=n;
            }else val+=c;
        }
        if(isAtEnd()) return Token{TokenType::String, "", startLine, startCol};
        advance(); // closing quote
        return Token{TokenType::String, val, startLine, startCol};
    }

    Token number(){
        int startLine=line, startCol=col;
        string val; bool hasDot=false;
        while(isdigit((unsigned char)peek()) || (!hasDot && peek()=='.')){
            if(peek()=='.') hasDot=true;
            val+=advance();
        }
        return Token{TokenType::Number, val, startLine, startCol};
    }

    Token identifier(){
        int startLine=line, startCol=col;
        string val; val+=advance();
        while(isIdentChar(peek())) val+=advance();
        if(val=="persona") return Token{TokenType::KwPersona, val, startLine, startCol};
        if(val=="TV") return Token{TokenType::KwTV, val, startLine, startCol};
        if(val=="shadow") return Token{TokenType::KwShadow, val, startLine, startCol};
        if(val=="junes") return Token{TokenType::KwJunes, val, startLine, startCol};
        if(val=="arcana") return Token{TokenType::KwArcana, val, startLine, startCol};
        if(val=="adachi") return Token{TokenType::KwAdachi, val, startLine, startCol};
        if(val=="true") return Token{TokenType::True, val, startLine, startCol};
        if(val=="false") return Token{TokenType::False, val, startLine, startCol};
        return Token{TokenType::Identifier, val, startLine, startCol};
    }

    Token next(){
        skipWhitespace();
        int tline=line, tcol=col;
        if(isAtEnd()) return Token{TokenType::End, "", tline, tcol};
        char c=peek();
        if(c=='"') return stringLiteral();
        if(isdigit((unsigned char)c)) return number();
        if(isIdentStart(c)) return identifier();
        // operators / symbols
        if(c=='('){ advance(); return Token{TokenType::LParen, "(", tline, tcol}; }
        if(c==')'){ advance(); return Token{TokenType::RParen, ")", tline, tcol}; }
        if(c=='{'){ advance(); return Token{TokenType::LBrace, "{", tline, tcol}; }
        if(c=='}'){ advance(); return Token{TokenType::RBrace, "}", tline, tcol}; }
        if(c==','){ advance(); return Token{TokenType::Comma, ",", tline, tcol}; }
        if(c==';'){ advance(); return Token{TokenType::Semicolon, ";", tline, tcol}; }
        if(c=='!' && peek2()=='='){ advance(); advance(); return Token{TokenType::NotEqual, "!=", tline, tcol}; }
        if(c=='!' ){ advance(); return Token{TokenType::Not, "!", tline, tcol}; }
        if(c=='=' && peek2()=='='){ advance(); advance(); return Token{TokenType::Equal, "==", tline, tcol}; }
        if(c=='='){ advance(); return Token{TokenType::Assign, "=", tline, tcol}; }
        if(c=='&' && peek2()=='&'){ advance(); advance(); return Token{TokenType::AndAnd, "&&", tline, tcol}; }
        if(c=='|' && peek2()=='|'){ advance(); advance(); return Token{TokenType::OrOr, "||", tline, tcol}; }
        if(c=='+'){ advance(); return Token{TokenType::Plus, "+", tline, tcol}; }
        if(c=='-'){ advance(); return Token{TokenType::Minus, "-", tline, tcol}; }
        if(c=='*'){ advance(); return Token{TokenType::Star, "*", tline, tcol}; }
        if(c=='/'){ advance(); return Token{TokenType::Slash, "/", tline, tcol}; }
        if(c=='%'){ advance(); return Token{TokenType::Percent, "%", tline, tcol}; }
        if(c=='<' && peek2()=='='){ advance(); advance(); return Token{TokenType::LessEq, "<=", tline, tcol}; }
        if(c=='>' && peek2()=='='){ advance(); advance(); return Token{TokenType::GreaterEq, ">=", tline, tcol}; }
        if(c=='<'){ advance(); return Token{TokenType::Less, "<", tline, tcol}; }
        if(c=='>'){ advance(); return Token{TokenType::Greater, ">", tline, tcol}; }
        // unknown
        advance();
        return Token{TokenType::End, "", tline, tcol};
    }
};

// ========== AST ==========

enum class TypeKind { Int, Float, String, Bool, Void, Unknown };

struct Expr { virtual ~Expr(){} };
struct Stmt { virtual ~Stmt(){} };

struct ExprLiteral : Expr {
    TypeKind t; string sval; // also stores number as text
    ExprLiteral(TypeKind t,string v):t(t),sval(move(v)){}
};

struct ExprVar : Expr { string name; ExprVar(string n):name(move(n)){} };

struct ExprUnary : Expr { string op; unique_ptr<Expr> rhs; ExprUnary(string o, unique_ptr<Expr> r):op(move(o)),rhs(move(r)){} };

struct ExprBinary : Expr { string op; unique_ptr<Expr> lhs, rhs; ExprBinary(unique_ptr<Expr> l,string o,unique_ptr<Expr> r):op(move(o)),lhs(move(l)),rhs(move(r)){} };

struct StmtExpr : Stmt { unique_ptr<Expr> expr; StmtExpr(unique_ptr<Expr> e):expr(move(e)){} };

struct StmtVarDecl : Stmt { string name; unique_ptr<Expr> init; StmtVarDecl(string n, unique_ptr<Expr> i):name(move(n)),init(move(i)){} };

struct StmtAssign : Stmt { string name; unique_ptr<Expr> value; StmtAssign(string n, unique_ptr<Expr> v):name(move(n)),value(move(v)){} };

struct StmtBlock : Stmt { vector<unique_ptr<Stmt>> stmts; };

struct StmtIf : Stmt { unique_ptr<Expr> cond; unique_ptr<StmtBlock> thenBlk; unique_ptr<StmtBlock> elseBlk; };

struct StmtWhile : Stmt { unique_ptr<Expr> cond; unique_ptr<StmtBlock> body; };

struct StmtReturn : Stmt { unique_ptr<Expr> value; StmtReturn(unique_ptr<Expr> v):value(move(v)){} };

struct ExprCall : Expr { string callee; vector<unique_ptr<Expr>> args; ExprCall(string c):callee(move(c)){} };

struct StmtFunc : Stmt {
    string name; vector<string> params; unique_ptr<StmtBlock> body; // must contain adachi return
};

struct Program { vector<unique_ptr<Stmt>> items; };

// ========== Parser ==========

struct Parser {
    vector<Token> tokens; size_t pos=0; vector<string> errors;
    Parser(Lexer &lex){
        while(true){ auto t=lex.next(); tokens.push_back(t); if(t.type==TokenType::End) break; }
    }
    const Token& peek() const { return tokens[pos]; }
    const Token& peek2() const { return tokens[min(pos+1, tokens.size()-1)]; }
    const Token& advance(){ if(pos<tokens.size()) pos++; return tokens[pos-1]; }
    bool match(TokenType t){ if(peek().type==t){ advance(); return true; } return false; }
    bool expect(TokenType t, const string& msg){ if(match(t)) return true; errors.push_back(msg); return false; }

    Program parseProgram(){
        Program p;
        while(peek().type!=TokenType::End){
            auto st = parseTopLevel();
            if(st) p.items.push_back(move(st)); else { // recover
                advance();
            }
        }
        return p;
    }

    unique_ptr<Stmt> parseTopLevel(){
        if(peek().type==TokenType::KwArcana) return parseFunction();
        return parseStatement();
    }

    unique_ptr<Stmt> parseStatement(){
        if(peek().type==TokenType::KwPersona) return parseVarDecl();
        if(peek().type==TokenType::KwTV) return parseIf();
        if(peek().type==TokenType::KwJunes) return parseWhile();
        if(peek().type==TokenType::LBrace) return parseBlock();
        // return inside function
        if(peek().type==TokenType::KwAdachi){
            advance();
            auto e = parseExpression();
            expect(TokenType::Semicolon, "Se esperaba ';' después de adachi(return)");
            return make_unique<StmtReturn>(move(e));
        }
        // assignment or expr statement
        if(peek().type==TokenType::Identifier && peek2().type==TokenType::Assign){
            string name = advance().lexeme; // ident
            advance(); // '='
            auto e = parseExpression();
            expect(TokenType::Semicolon, "Se esperaba ';' tras asignación");
            return make_unique<StmtAssign>(name, move(e));
        }
        auto e = parseExpression();
        expect(TokenType::Semicolon, "Se esperaba ';' tras expresión");
        return make_unique<StmtExpr>(move(e));
    }

    unique_ptr<Stmt> parseVarDecl(){
        advance(); // persona
        if(peek().type!=TokenType::Identifier){ errors.push_back("Se esperaba nombre de variable tras 'persona'"); return nullptr; }
        string name = advance().lexeme;
        expect(TokenType::Assign, "Se esperaba '=' en declaración 'persona'");
        auto e = parseExpression();
        expect(TokenType::Semicolon, "Se esperaba ';' al final de la declaración");
        return make_unique<StmtVarDecl>(name, move(e));
    }

    unique_ptr<Stmt> parseBlock(){
        auto blk = make_unique<StmtBlock>();
        expect(TokenType::LBrace, "Se esperaba '{'");
        while(peek().type!=TokenType::RBrace && peek().type!=TokenType::End){
            auto st = parseStatement();
            if(st) blk->stmts.push_back(move(st)); else advance();
        }
        expect(TokenType::RBrace, "Se esperaba '}'");
        return blk;
    }

    unique_ptr<Stmt> parseIf(){
        advance(); // TV
        expect(TokenType::LParen, "Se esperaba '(' en TV(if)");
        auto cond = parseExpression();
        expect(TokenType::RParen, "Se esperaba ')' en TV(if)");
        auto thenBlk = unique_ptr<StmtBlock>(static_cast<StmtBlock*>(parseBlock().release()));
        unique_ptr<StmtBlock> elseBlk;
        if(peek().type==TokenType::KwShadow){
            advance();
            // allow optional parentheses shadow(else)? We'll ignore optional text and just expect a block
            if(peek().type==TokenType::LParen){
                // consume until ')'
                int depth=1; advance();
                while(depth>0 && peek().type!=TokenType::End){ if(peek().type==TokenType::LParen) depth++; else if(peek().type==TokenType::RParen) depth--; advance(); }
            }
            elseBlk = unique_ptr<StmtBlock>(static_cast<StmtBlock*>(parseBlock().release()));
        }
        auto node = make_unique<StmtIf>(); node->cond=move(cond); node->thenBlk=move(thenBlk); node->elseBlk=move(elseBlk); return node;
    }

    unique_ptr<Stmt> parseWhile(){
        advance(); // junes
        expect(TokenType::LParen, "Se esperaba '(' en junes(while)");
        auto cond = parseExpression();
        expect(TokenType::RParen, "Se esperaba ')' en junes(while)");
        auto body = unique_ptr<StmtBlock>(static_cast<StmtBlock*>(parseBlock().release()));
        auto w = make_unique<StmtWhile>(); w->cond=move(cond); w->body=move(body); return w;
    }

    unique_ptr<Stmt> parseFunction(){
        advance(); // arcana
        if(peek().type!=TokenType::Identifier){ errors.push_back("Se esperaba nombre de función tras 'arcana'"); return nullptr; }
        string name = advance().lexeme;
        expect(TokenType::LParen, "Se esperaba '(' tras nombre de función");
        vector<string> params;
        if(peek().type!=TokenType::RParen){
            do{
                if(peek().type!=TokenType::Identifier){ errors.push_back("Parámetro inválido en 'arcana'"); break; }
                params.push_back(advance().lexeme);
            } while(match(TokenType::Comma));
        }
        expect(TokenType::RParen, "Se esperaba ')' tras parámetros");
        auto body = unique_ptr<StmtBlock>(static_cast<StmtBlock*>(parseBlock().release()));
        auto fn = make_unique<StmtFunc>(); fn->name=name; fn->params=params; fn->body=move(body); return fn;
    }

    // Expressions: precedence
    // or (||) -> and (&&) -> equality (==,!=) -> rel (<,<=,>,>=) -> add (+,-) -> mul (*,/,%) -> unary (!,-) -> primary

    unique_ptr<Expr> parseExpression(){ return parseOr(); }

    unique_ptr<Expr> parseOr(){
        auto e = parseAnd();
        while(peek().type==TokenType::OrOr){ advance(); e = make_unique<ExprBinary>(move(e), "||", parseAnd()); }
        return e;
    }
    unique_ptr<Expr> parseAnd(){
        auto e = parseEquality();
        while(peek().type==TokenType::AndAnd){ advance(); e = make_unique<ExprBinary>(move(e), "&&", parseEquality()); }
        return e;
    }
    unique_ptr<Expr> parseEquality(){
        auto e = parseRel();
        while(peek().type==TokenType::Equal || peek().type==TokenType::NotEqual){
            string op = advance().lexeme; e = make_unique<ExprBinary>(move(e), op, parseRel());
        }
        return e;
    }
    unique_ptr<Expr> parseRel(){
        auto e = parseAdd();
        while(peek().type==TokenType::Less || peek().type==TokenType::LessEq || peek().type==TokenType::Greater || peek().type==TokenType::GreaterEq){
            string op = advance().lexeme; e = make_unique<ExprBinary>(move(e), op, parseAdd());
        }
        return e;
    }
    unique_ptr<Expr> parseAdd(){
        auto e = parseMul();
        while(peek().type==TokenType::Plus || peek().type==TokenType::Minus){ string op=advance().lexeme; e=make_unique<ExprBinary>(move(e), op, parseMul()); }
        return e;
    }
    unique_ptr<Expr> parseMul(){
        auto e = parseUnary();
        while(peek().type==TokenType::Star || peek().type==TokenType::Slash || peek().type==TokenType::Percent){ string op=advance().lexeme; e=make_unique<ExprBinary>(move(e), op, parseUnary()); }
        return e;
    }
    unique_ptr<Expr> parseUnary(){
        if(peek().type==TokenType::Not){ advance(); return make_unique<ExprUnary>("!", parseUnary()); }
        if(peek().type==TokenType::Minus){ advance(); return make_unique<ExprUnary>("-", parseUnary()); }
        return parsePrimary();
    }
    unique_ptr<Expr> parsePrimary(){
        if(peek().type==TokenType::Number){ string v=advance().lexeme; if(v.find('.')!=string::npos) return make_unique<ExprLiteral>(TypeKind::Float,v); else return make_unique<ExprLiteral>(TypeKind::Int,v); }
        if(peek().type==TokenType::String){ string v=advance().lexeme; return make_unique<ExprLiteral>(TypeKind::String, v); }
        if(peek().type==TokenType::True){ advance(); return make_unique<ExprLiteral>(TypeKind::Bool, "true"); }
        if(peek().type==TokenType::False){ advance(); return make_unique<ExprLiteral>(TypeKind::Bool, "false"); }
        if(peek().type==TokenType::Identifier){
            string name=advance().lexeme;
            // call?
            if(peek().type==TokenType::LParen){
                advance();
                auto call = make_unique<ExprCall>(name);
                if(peek().type!=TokenType::RParen){
                    do{ call->args.push_back(parseExpression()); } while(match(TokenType::Comma));
                }
                expect(TokenType::RParen, "Se esperaba ')' tras argumentos");
                return call;
            }
            return make_unique<ExprVar>(name);
        }
        if(match(TokenType::LParen)){
            auto e = parseExpression(); expect(TokenType::RParen, "Se esperaba ')' en expresión"); return e;
        }
        errors.push_back("Expresión primaria inválida");
        return make_unique<ExprLiteral>(TypeKind::Int, "0");
    }
};

// ========== Semantic (simple) ==========

struct Symbol { TypeKind type; };

struct Scope {
    unordered_map<string, Symbol> table;
    Scope* parent=nullptr;
    optional<Symbol> get(const string& n){
        if(table.count(n)) return table[n];
        if(parent) return parent->get(n);
        return nullopt;
    }
    bool define(const string& n, Symbol s){ if(table.count(n)) return false; table[n]=s; return true; }
};

static TypeKind binResult(TypeKind a, TypeKind b, const string& op, vector<string>& errs){
    // numeric ops: + - * / %
    auto numeric = [&](TypeKind t){ return t==TypeKind::Int || t==TypeKind::Float; };
    if(op=="+"||op=="-"||op=="*"||op=="/"||op=="%"){
        if(numeric(a) && numeric(b)) return (a==TypeKind::Float||b==TypeKind::Float)?TypeKind::Float:TypeKind::Int;
        if(op=="+" && a==TypeKind::String && b==TypeKind::String) return TypeKind::String;
        errs.push_back("Operación aritmética inválida entre tipos"); return TypeKind::Unknown;
    }
    if(op=="=="||op=="!="||op=="<"||op=="<="||op==">"||op==">="){
        if(a==b || (numeric(a)&&numeric(b))) return TypeKind::Bool; errs.push_back("Comparación inválida"); return TypeKind::Bool;
    }
    if(op=="&&"||op=="||"){
        if(a==TypeKind::Bool && b==TypeKind::Bool) return TypeKind::Bool; errs.push_back("Operación lógica requiere bool"); return TypeKind::Bool;
    }
    return TypeKind::Unknown;
}

static TypeKind unifyUnary(TypeKind a, const string& op, vector<string>& errs){
    if(op=="!"){
        if(a==TypeKind::Bool) return TypeKind::Bool; errs.push_back("'!' requiere bool"); return TypeKind::Bool;
    }
    if(op=="-"){
        if(a==TypeKind::Int || a==TypeKind::Float) return a; errs.push_back("Negación requiere numérico"); return TypeKind::Int;
    }
    return TypeKind::Unknown;
}

struct Analyzer {
    vector<string> errors;

    TypeKind infer(Expr* e, Scope* sc){
        if(auto lit=dynamic_cast<ExprLiteral*>(e)) return lit->t;
        if(auto v=dynamic_cast<ExprVar*>(e)){
            auto s = sc->get(v->name); if(!s){ errors.push_back("Variable no definida: "+v->name); return TypeKind::Unknown; } return s->type;
        }
        if(auto u=dynamic_cast<ExprUnary*>(e)){
            auto t = infer(u->rhs.get(), sc); return unifyUnary(t,u->op,errors);
        }
        if(auto b=dynamic_cast<ExprBinary*>(e)){
            auto lt = infer(b->lhs.get(), sc); auto rt = infer(b->rhs.get(), sc); return binResult(lt,rt,b->op,errors);
        }
        if(auto c=dynamic_cast<ExprCall*>(e)){
            // functions must be defined in global scope as Symbol with type indicating return; we'll store functions in a separate map
            // For simplicity, mark return type after first analysis pass. Here fallback to int.
            return TypeKind::Unknown;
        }
        return TypeKind::Unknown;
    }

    void analyzeBlock(StmtBlock* blk, Scope* sc){
        Scope inner; inner.parent=sc;
        for(auto& st : blk->stmts) analyzeStmt(st.get(), &inner);
    }

    void analyzeStmt(Stmt* s, Scope* sc){
        if(auto d=dynamic_cast<StmtVarDecl*>(s)){
            auto t = infer(d->init.get(), sc);
            if(!sc->define(d->name, Symbol{t})) errors.push_back("Variable ya definida: "+d->name);
        } else if(auto a=dynamic_cast<StmtAssign*>(s)){
            auto sym = sc->get(a->name); if(!sym){ errors.push_back("Asignación a variable no definida: "+a->name); }
            auto t = infer(a->value.get(), sc);
            if(sym && sym->type!=TypeKind::Unknown && t!=TypeKind::Unknown && sym->type!=t){
                // allow numeric widening int->float
                if(!(sym->type==TypeKind::Float && t==TypeKind::Int))
                    errors.push_back("Tipos incompatibles en asignación a "+a->name);
            }
        } else if(auto b=dynamic_cast<StmtBlock*>(s)){
            analyzeBlock(b, sc);
        } else if(auto i=dynamic_cast<StmtIf*>(s)){
            auto ct = infer(i->cond.get(), sc); if(ct!=TypeKind::Bool) errors.push_back("Condición de TV(if) debe ser bool");
            analyzeBlock(i->thenBlk.get(), sc);
            if(i->elseBlk) analyzeBlock(i->elseBlk.get(), sc);
        } else if(auto w=dynamic_cast<StmtWhile*>(s)){
            auto ct = infer(w->cond.get(), sc); if(ct!=TypeKind::Bool) errors.push_back("Condición de junes(while) debe ser bool");
            analyzeBlock(w->body.get(), sc);
        } else if(auto r=dynamic_cast<StmtReturn*>(s)){
            (void)r; // checked during function analysis
        } else if(auto e=dynamic_cast<StmtExpr*>(s)){
            (void)e; // ok
        } else if(auto f=dynamic_cast<StmtFunc*>(s)){
            // define params in function scope; infer return from adachi
            Scope fnScope; fnScope.parent=sc;
            for(auto& p : f->params){ if(!fnScope.define(p, Symbol{TypeKind::Unknown})) errors.push_back("Parámetro duplicado: "+p); }
            // walk to find return type by last StmtReturn in body (simple)
            TypeKind ret=TypeKind::Void;
            for(auto& st : f->body->stmts){
                if(auto r=dynamic_cast<StmtReturn*>(st.get())){ ret = infer(r->value.get(), &fnScope); }
            }
            // register function symbol in global scope as name with type ret
            sc->define(f->name, Symbol{ret});
            // analyze body after having symbol
            analyzeBlock(f->body.get(), &fnScope);
        }
    }

    void analyze(Program& prog){
        Scope global; global.parent=nullptr;
        // first pass: register function names to allow calls
        for(auto& it : prog.items){ if(auto f=dynamic_cast<StmtFunc*>(it.get())){ global.define(f->name, Symbol{TypeKind::Unknown}); } }
        for(auto& it : prog.items){ analyzeStmt(it.get(), &global); }
    }
};

// ========== Codegen to C ==========

struct CG {
    ostringstream out;
    struct Env { unordered_map<string, TypeKind> vars; Env* parent=nullptr; optional<TypeKind> get(const string& n){ if(vars.count(n)) return vars[n]; if(parent) return parent->get(n); return nullopt; } void set(const string& n, TypeKind t){ vars[n]=t; } };

    static string typeNameC(TypeKind t){
        switch(t){ case TypeKind::Int: return "int"; case TypeKind::Float: return "double"; case TypeKind::Bool: return "bool"; case TypeKind::String: return "const char*"; case TypeKind::Void: return "void"; default: return "int"; }
    }

    // naive infer again for codegen (ideally reuse semantic types)
    TypeKind inferExpr(Expr* e, Env* env){
        if(auto lit=dynamic_cast<ExprLiteral*>(e)) return lit->t;
        if(auto v=dynamic_cast<ExprVar*>(e)){ auto t=env->get(v->name); return t.value_or(TypeKind::Int); }
        if(auto u=dynamic_cast<ExprUnary*>(e)){
            auto t = inferExpr(u->rhs.get(), env); if(u->op=="-") return t; if(u->op=="!") return TypeKind::Bool; return t;
        }
        if(auto b=dynamic_cast<ExprBinary*>(e)){
            auto lt=inferExpr(b->lhs.get(), env), rt=inferExpr(b->rhs.get(), env);
            if(b->op=="+"||b->op=="-"||b->op=="*"||b->op=="/"||b->op=="%") return (lt==TypeKind::Float||rt==TypeKind::Float)?TypeKind::Float:TypeKind::Int;
            if(b->op=="=="||b->op=="!="||b->op=="<"||b->op=="<="||b->op==">"||b->op==">=") return TypeKind::Bool;
            if(b->op=="&&"||b->op=="||") return TypeKind::Bool;
            return TypeKind::Int;
        }
        if(auto c=dynamic_cast<ExprCall*>(e)){
            // assume int return if unknown
            return TypeKind::Int;
        }
        return TypeKind::Int;
    }

    void emitExpr(Expr* e, Env* env){
        if(auto lit=dynamic_cast<ExprLiteral*>(e)){
            if(lit->t==TypeKind::String){ out << '"';
                // escape minimal
                for(char ch: lit->sval){ if(ch=='"'||ch=='\\') out << '\\' << ch; else if(ch=='\n') out << "\\n"; else out << ch; }
                out << '"';
            } else if(lit->t==TypeKind::Bool){ out << (lit->sval=="true"?"true":"false"); }
            else out << lit->sval;
            return;
        }
        if(auto v=dynamic_cast<ExprVar*>(e)){ out << v->name; return; }
        if(auto u=dynamic_cast<ExprUnary*>(e)){ out << '(' << u->op; emitExpr(u->rhs.get(), env); out << ')'; return; }
        if(auto b=dynamic_cast<ExprBinary*>(e)){
            out << '('; emitExpr(b->lhs.get(), env); out << ' ' << b->op << ' '; emitExpr(b->rhs.get(), env); out << ')'; return;
        }
        if(auto c=dynamic_cast<ExprCall*>(e)){
            out << c->callee << '('; for(size_t i=0;i<c->args.size();++i){ if(i) out << ", "; emitExpr(c->args[i].get(), env);} out << ')'; return;
        }
        out << 0;
    }

    void emitBlock(StmtBlock* blk, Env* env){
        Env inner; inner.parent=env;
        out << "{\n";
        for(auto& st : blk->stmts) emitStmt(st.get(), &inner);
        out << "}\n";
    }

    void emitPrintExpr(Expr* e, Env* env){
        auto t = inferExpr(e, env);
        out << "printf(";
        if(t==TypeKind::Int) out << "\"%d\\n\",";
        else if(t==TypeKind::Float) out << "\"%g\\n\",";
        else if(t==TypeKind::Bool) out << "\"%s\\n\",";
        else if(t==TypeKind::String) out << "\"%s\\n\",";
        else out << "\"%d\\n\",";
        if(t==TypeKind::Bool){ out << '('; emitExpr(e, env); out << ")?\"true\":\"false\""; }
        else { emitExpr(e, env); }
        out << ");\n";
    }

    void emitStmt(Stmt* s, Env* env){
        if(auto d=dynamic_cast<StmtVarDecl*>(s)){
            auto t = inferExpr(d->init.get(), env); env->set(d->name, t);
            out << typeNameC(t) << ' ' << d->name << " = "; emitExpr(d->init.get(), env); out << ";\n";
        } else if(auto a=dynamic_cast<StmtAssign*>(s)){
            out << a->name << " = "; emitExpr(a->value.get(), env); out << ";\n";
        } else if(auto b=dynamic_cast<StmtBlock*>(s)){
            emitBlock(b, env);
        } else if(auto i=dynamic_cast<StmtIf*>(s)){
            out << "if ("; emitExpr(i->cond.get(), env); out << ")\n"; emitBlock(i->thenBlk.get(), env);
            if(i->elseBlk){ out << "else\n"; emitBlock(i->elseBlk.get(), env); }
        } else if(auto w=dynamic_cast<StmtWhile*>(s)){
            out << "while ("; emitExpr(w->cond.get(), env); out << ")\n"; emitBlock(w->body.get(), env);
        } else if(auto r=dynamic_cast<StmtReturn*>(s)){
            out << "return "; emitExpr(r->value.get(), env); out << ";\n";
        } else if(auto e=dynamic_cast<StmtExpr*>(s)){
            // print expression result as per requirement
            emitPrintExpr(e->expr.get(), env);
        } else if(auto f=dynamic_cast<StmtFunc*>(s)){
            // function scope for params first, so we can infer return type safely even if env is null
            Env fn; fn.parent=env; for(auto&p:f->params) fn.set(p, TypeKind::Float);
            // infer return type from last return in body using function scope
            TypeKind ret=TypeKind::Void;
            for(auto& st : f->body->stmts){ if(auto r=dynamic_cast<StmtReturn*>(st.get())) ret=inferExpr(r->value.get(), &fn); }
            out << typeNameC(ret) << ' ' << f->name << '(';
            for(size_t i=0;i<f->params.size();++i){ if(i) out << ", "; out << "double " << f->params[i]; }
            out << ")\n";
            emitBlock(f->body.get(), &fn);
        }
    }

    string emitProgram(Program& prog){
        out << "#include <stdio.h>\n#include <stdbool.h>\n\n";
        // forward decls (simplify: none)
        // emit functions first, then main with top-level statements
        vector<Stmt*> top;
        for(auto& it : prog.items){ if(dynamic_cast<StmtFunc*>(it.get())) emitStmt(it.get(), nullptr); else top.push_back(it.get()); }
        out << "int main(){\n";
        Env mainEnv; mainEnv.parent=nullptr;
        for(auto* st : top) emitStmt(st, &mainEnv);
        out << "return 0;\n}\n";
        return out.str();
    }
};

// ========== CLI ==========

int main(int argc, char** argv){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if(argc < 2){
        cerr << "Uso: persona_compiler <input.plang> -o <output.c>\n";
        return 1;
    }
    string inPath; string outPath="out.c";
    for(int i=1;i<argc;i++){
        string a=argv[i];
        if(a=="-o" && i+1<argc){ outPath=argv[++i]; }
        else if(inPath.empty()) inPath=a;
    }
    if(inPath.empty()){ cerr << "Error: falta archivo de entrada .plang\n"; return 1; }

    ifstream fin(inPath); if(!fin){ cerr << "No se pudo abrir " << inPath << "\n"; return 1; }
    string src((istreambuf_iterator<char>(fin)), istreambuf_iterator<char>());

    Lexer lex(src); Parser parser(lex); Program prog = parser.parseProgram();
    if(!parser.errors.empty()){
        cerr << "Errores sintácticos:\n";
        for(auto& e : parser.errors) cerr << " - " << e << "\n";
        return 2;
    }
    Analyzer an; an.analyze(prog);
    if(!an.errors.empty()){
        cerr << "Errores semánticos:\n";
        for(auto& e : an.errors) cerr << " - " << e << "\n";
        return 3;
    }

    CG cg; string code = cg.emitProgram(prog);
    ofstream fout(outPath); if(!fout){ cerr << "No se pudo escribir " << outPath << "\n"; return 1; }
    fout << code; fout.close();

    cout << "Generado: " << outPath << "\n";
    return 0;
}

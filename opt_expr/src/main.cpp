#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace verilog_opt {

enum class TokenKind {
  Eof,
  Identifier,
  Number,
  KeywordModule,
  KeywordEndmodule,
  KeywordInput,
  KeywordOutput,
  KeywordWire,
  KeywordAssign,
  LParen,
  RParen,
  Comma,
  Semicolon,
  Equal,
  Tilde,
  Amp,
  Pipe,
  Caret,
};

struct Token {
  TokenKind kind;
  std::string text;
  size_t pos = 0;
};

class Lexer {
public:
  explicit Lexer(std::string src) : src_(std::move(src)) {}

  Token Next() {
    SkipSpaceAndComments();
    if (idx_ >= src_.size())
      return Token{TokenKind::Eof, "", idx_};

    const size_t start = idx_;
    const char c = src_[idx_];

    if (IsIdentStart(c)) {
      idx_++;
      while (idx_ < src_.size() && IsIdentContinue(src_[idx_]))
        idx_++;
      std::string t = src_.substr(start, idx_ - start);
      if (t == "module")
        return Token{TokenKind::KeywordModule, t, start};
      if (t == "endmodule")
        return Token{TokenKind::KeywordEndmodule, t, start};
      if (t == "input")
        return Token{TokenKind::KeywordInput, t, start};
      if (t == "output")
        return Token{TokenKind::KeywordOutput, t, start};
      if (t == "wire")
        return Token{TokenKind::KeywordWire, t, start};
      if (t == "assign")
        return Token{TokenKind::KeywordAssign, t, start};
      return Token{TokenKind::Identifier, t, start};
    }

    if (std::isdigit(static_cast<unsigned char>(c))) {
      idx_++;
      while (idx_ < src_.size()) {
        char cc = src_[idx_];
        if (std::isalnum(static_cast<unsigned char>(cc)) || cc == '\'' || cc == '_')
          idx_++;
        else
          break;
      }
      std::string t = src_.substr(start, idx_ - start);
      return Token{TokenKind::Number, t, start};
    }

    idx_++;
    switch (c) {
    case '(':
      return Token{TokenKind::LParen, "(", start};
    case ')':
      return Token{TokenKind::RParen, ")", start};
    case ',':
      return Token{TokenKind::Comma, ",", start};
    case ';':
      return Token{TokenKind::Semicolon, ";", start};
    case '=':
      return Token{TokenKind::Equal, "=", start};
    case '~':
      return Token{TokenKind::Tilde, "~", start};
    case '&':
      return Token{TokenKind::Amp, "&", start};
    case '|':
      return Token{TokenKind::Pipe, "|", start};
    case '^':
      return Token{TokenKind::Caret, "^", start};
    default:
      throw std::runtime_error("unexpected character at position " + std::to_string(start));
    }
  }

private:
  static bool IsIdentStart(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '$';
  }

  static bool IsIdentContinue(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '$';
  }

  void SkipSpaceAndComments() {
    while (idx_ < src_.size()) {
      char c = src_[idx_];
      if (std::isspace(static_cast<unsigned char>(c))) {
        idx_++;
        continue;
      }

      if (c == '/' && idx_ + 1 < src_.size() && src_[idx_ + 1] == '/') {
        idx_ += 2;
        while (idx_ < src_.size() && src_[idx_] != '\n')
          idx_++;
        continue;
      }

      if (c == '/' && idx_ + 1 < src_.size() && src_[idx_ + 1] == '*') {
        idx_ += 2;
        while (idx_ + 1 < src_.size()) {
          if (src_[idx_] == '*' && src_[idx_ + 1] == '/') {
            idx_ += 2;
            break;
          }
          idx_++;
        }
        continue;
      }

      break;
    }
  }

  std::string src_;
  size_t idx_ = 0;
};

enum class ExprKind {
  Ident,
  Const,
  Not,
  And,
  Or,
  Xor,
};

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Expr {
  ExprKind kind;
  std::string ident;
  bool cval = false;
  ExprPtr a;
  ExprPtr b;
};

static ExprPtr MakeIdent(std::string id) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Ident;
  e->ident = std::move(id);
  return e;
}

static ExprPtr MakeConst(bool v) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Const;
  e->cval = v;
  return e;
}

static ExprPtr MakeUnary(ExprKind k, ExprPtr x) {
  auto e = std::make_shared<Expr>();
  e->kind = k;
  e->a = std::move(x);
  return e;
}

static ExprPtr MakeBinary(ExprKind k, ExprPtr x, ExprPtr y) {
  auto e = std::make_shared<Expr>();
  e->kind = k;
  e->a = std::move(x);
  e->b = std::move(y);
  return e;
}

static bool ExprEquals(const ExprPtr &x, const ExprPtr &y) {
  if (x.get() == y.get())
    return true;
  if (!x || !y)
    return false;
  if (x->kind != y->kind)
    return false;
  switch (x->kind) {
  case ExprKind::Ident:
    return x->ident == y->ident;
  case ExprKind::Const:
    return x->cval == y->cval;
  case ExprKind::Not:
    return ExprEquals(x->a, y->a);
  case ExprKind::And:
  case ExprKind::Or:
  case ExprKind::Xor:
    return ExprEquals(x->a, y->a) && ExprEquals(x->b, y->b);
  }
  return false;
}

static int Prec(const ExprKind k) {
  switch (k) {
  case ExprKind::Ident:
  case ExprKind::Const:
    return 4;
  case ExprKind::Not:
    return 3;
  case ExprKind::And:
    return 2;
  case ExprKind::Xor:
    return 1;
  case ExprKind::Or:
    return 0;
  }
  return 0;
}

static std::string ExprToString(const ExprPtr &e, int parentPrec = -1) {
  if (!e)
    return "";
  std::string s;
  switch (e->kind) {
  case ExprKind::Ident:
    s = e->ident;
    break;
  case ExprKind::Const:
    s = e->cval ? "1'b1" : "1'b0";
    break;
  case ExprKind::Not: {
    std::string inner = ExprToString(e->a, Prec(ExprKind::Not));
    s = "~" + inner;
    break;
  }
  case ExprKind::And:
  case ExprKind::Or:
  case ExprKind::Xor: {
    const char op = (e->kind == ExprKind::And) ? '&' : (e->kind == ExprKind::Or) ? '|' : '^';
    std::string lhs = ExprToString(e->a, Prec(e->kind));
    std::string rhs = ExprToString(e->b, Prec(e->kind));
    s = lhs + " " + op + " " + rhs;
    break;
  }
  }

  if (parentPrec >= 0 && Prec(e->kind) < parentPrec)
    return "(" + s + ")";
  return s;
}

static std::string ExprKey(const ExprPtr &e) {
  if (!e)
    return "";
  switch (e->kind) {
  case ExprKind::Ident:
    return "I:" + e->ident;
  case ExprKind::Const:
    return std::string("C:") + (e->cval ? "1" : "0");
  case ExprKind::Not:
    return "N(" + ExprKey(e->a) + ")";
  case ExprKind::And:
    return "A(" + ExprKey(e->a) + "," + ExprKey(e->b) + ")";
  case ExprKind::Or:
    return "O(" + ExprKey(e->a) + "," + ExprKey(e->b) + ")";
  case ExprKind::Xor:
    return "X(" + ExprKey(e->a) + "," + ExprKey(e->b) + ")";
  }
  return "";
}

static std::optional<bool> ParseConst01(const std::string &t) {
  auto lower = t;
  for (auto &c : lower)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

  if (lower == "0")
    return false;
  if (lower == "1")
    return true;

  const auto apos = lower.find('\'');
  if (apos == std::string::npos)
    return std::nullopt;
  if (apos + 2 >= lower.size())
    return std::nullopt;
  const char base = lower[apos + 1];
  if (base != 'b')
    return std::nullopt;
  const char v = lower[apos + 2];
  if (v == '0')
    return false;
  if (v == '1')
    return true;
  return std::nullopt;
}

class Parser {
public:
  explicit Parser(std::string src) : lex_(std::move(src)) { Advance(); }

  struct Decl {
    enum class Kind { Input, Output, Wire };
    Kind kind;
    std::vector<std::string> names;
  };

  struct Assign {
    std::string lhs;
    ExprPtr rhs;
  };

  struct Module {
    std::string name;
    std::vector<std::string> ports;
    std::vector<Decl> decls;
    std::vector<Assign> assigns;
  };

  Module ParseModule() {
    Expect(TokenKind::KeywordModule);
    std::string name = ExpectIdent();
    Expect(TokenKind::LParen);
    std::vector<std::string> ports;
    if (!Is(TokenKind::RParen)) {
      ports.push_back(ExpectIdent());
      while (Accept(TokenKind::Comma))
        ports.push_back(ExpectIdent());
    }
    Expect(TokenKind::RParen);
    Expect(TokenKind::Semicolon);

    Module m;
    m.name = std::move(name);
    m.ports = std::move(ports);

    while (Is(TokenKind::KeywordInput) || Is(TokenKind::KeywordOutput) || Is(TokenKind::KeywordWire)) {
      m.decls.push_back(ParseDecl());
    }

    while (Is(TokenKind::KeywordAssign)) {
      m.assigns.push_back(ParseAssign());
    }

    Expect(TokenKind::KeywordEndmodule);
    return m;
  }

private:
  Decl ParseDecl() {
    Decl d;
    if (Accept(TokenKind::KeywordInput))
      d.kind = Decl::Kind::Input;
    else if (Accept(TokenKind::KeywordOutput))
      d.kind = Decl::Kind::Output;
    else if (Accept(TokenKind::KeywordWire))
      d.kind = Decl::Kind::Wire;
    else
      throw std::runtime_error("expected declaration");

    d.names.push_back(ExpectIdent());
    while (Accept(TokenKind::Comma))
      d.names.push_back(ExpectIdent());
    Expect(TokenKind::Semicolon);
    return d;
  }

  Assign ParseAssign() {
    Expect(TokenKind::KeywordAssign);
    std::string lhs = ExpectIdent();
    Expect(TokenKind::Equal);
    ExprPtr rhs = ParseExprOr();
    Expect(TokenKind::Semicolon);
    return Assign{std::move(lhs), std::move(rhs)};
  }

  ExprPtr ParseExprOr() {
    ExprPtr lhs = ParseExprXor();
    while (Accept(TokenKind::Pipe)) {
      ExprPtr rhs = ParseExprXor();
      lhs = MakeBinary(ExprKind::Or, std::move(lhs), std::move(rhs));
    }
    return lhs;
  }

  ExprPtr ParseExprXor() {
    ExprPtr lhs = ParseExprAnd();
    while (Accept(TokenKind::Caret)) {
      ExprPtr rhs = ParseExprAnd();
      lhs = MakeBinary(ExprKind::Xor, std::move(lhs), std::move(rhs));
    }
    return lhs;
  }

  ExprPtr ParseExprAnd() {
    ExprPtr lhs = ParseExprUnary();
    while (Accept(TokenKind::Amp)) {
      ExprPtr rhs = ParseExprUnary();
      lhs = MakeBinary(ExprKind::And, std::move(lhs), std::move(rhs));
    }
    return lhs;
  }

  ExprPtr ParseExprUnary() {
    if (Accept(TokenKind::Tilde))
      return MakeUnary(ExprKind::Not, ParseExprUnary());
    return ParseExprPrimary();
  }

  ExprPtr ParseExprPrimary() {
    if (Is(TokenKind::Identifier))
      return MakeIdent(Consume().text);
    if (Is(TokenKind::Number)) {
      std::string t = Consume().text;
      auto c = ParseConst01(t);
      if (!c.has_value())
        throw std::runtime_error("only supports 0/1 constants in form 0/1/1'b0/1'b1");
      return MakeConst(*c);
    }
    if (Accept(TokenKind::LParen)) {
      ExprPtr e = ParseExprOr();
      Expect(TokenKind::RParen);
      return e;
    }
    throw std::runtime_error("unexpected token in expression at position " + std::to_string(tok_.pos));
  }

  bool Is(TokenKind k) const { return tok_.kind == k; }

  bool Accept(TokenKind k) {
    if (!Is(k))
      return false;
    Advance();
    return true;
  }

  void Expect(TokenKind k) {
    if (!Is(k))
      throw std::runtime_error("unexpected token '" + tok_.text + "' at position " + std::to_string(tok_.pos));
    Advance();
  }

  std::string ExpectIdent() {
    if (!Is(TokenKind::Identifier))
      throw std::runtime_error("expected identifier at position " + std::to_string(tok_.pos));
    std::string t = tok_.text;
    Advance();
    return t;
  }

  Token Consume() {
    Token t = tok_;
    Advance();
    return t;
  }

  void Advance() { tok_ = lex_.Next(); }

  Lexer lex_;
  Token tok_;
};

struct Env {
  std::unordered_map<std::string, bool> consts;
  std::unordered_map<std::string, std::string> alias;
};

static std::optional<bool> ResolveConst(const Env &env, const std::string &id) {
  std::string cur = id;
  for (int i = 0; i < 64; i++) {
    auto itc = env.consts.find(cur);
    if (itc != env.consts.end())
      return itc->second;
    auto ita = env.alias.find(cur);
    if (ita == env.alias.end())
      return std::nullopt;
    cur = ita->second;
  }
  return std::nullopt;
}

static std::string ResolveAlias(const Env &env, const std::string &id) {
  std::string cur = id;
  for (int i = 0; i < 64; i++) {
    auto ita = env.alias.find(cur);
    if (ita == env.alias.end())
      return cur;
    cur = ita->second;
  }
  return cur;
}

static ExprPtr Substitute(const ExprPtr &e, const Env &env, bool &changed) {
  if (!e)
    return e;
  switch (e->kind) {
  case ExprKind::Ident: {
    if (auto c = ResolveConst(env, e->ident); c.has_value()) {
      changed = true;
      return MakeConst(*c);
    }
    std::string rid = ResolveAlias(env, e->ident);
    if (rid != e->ident) {
      changed = true;
      return MakeIdent(rid);
    }
    return e;
  }
  case ExprKind::Const:
    return e;
  case ExprKind::Not: {
    bool c = false;
    ExprPtr a = Substitute(e->a, env, c);
    if (c) {
      changed = true;
      return MakeUnary(ExprKind::Not, std::move(a));
    }
    return e;
  }
  case ExprKind::And:
  case ExprKind::Or:
  case ExprKind::Xor: {
    bool c1 = false;
    bool c2 = false;
    ExprPtr a = Substitute(e->a, env, c1);
    ExprPtr b = Substitute(e->b, env, c2);
    if (c1 || c2) {
      changed = true;
      return MakeBinary(e->kind, std::move(a), std::move(b));
    }
    return e;
  }
  }
  return e;
}

static ExprPtr Simplify(const ExprPtr &e, bool &changed);

static ExprPtr SimplifyNot(const ExprPtr &e, bool &changed) {
  bool c = false;
  ExprPtr inner = Simplify(e->a, c);
  if (c)
    changed = true;

  if (inner->kind == ExprKind::Const) {
    changed = true;
    return MakeConst(!inner->cval);
  }
  if (inner->kind == ExprKind::Not) {
    changed = true;
    return inner->a;
  }
  if (inner.get() != e->a.get())
    return MakeUnary(ExprKind::Not, inner);
  return e;
}

static ExprPtr SimplifyBinary(const ExprPtr &e, bool &changed) {
  bool c1 = false;
  bool c2 = false;
  ExprPtr a = Simplify(e->a, c1);
  ExprPtr b = Simplify(e->b, c2);
  if (c1 || c2)
    changed = true;

  const auto kind = e->kind;

  if (kind == ExprKind::And || kind == ExprKind::Or || kind == ExprKind::Xor) {
    const auto ka = ExprKey(a);
    const auto kb = ExprKey(b);
    if (kb < ka) {
      changed = true;
      std::swap(a, b);
    }
  }

  if (a->kind == ExprKind::Const && b->kind == ExprKind::Const) {
    changed = true;
    const bool av = a->cval;
    const bool bv = b->cval;
    if (kind == ExprKind::And)
      return MakeConst(av & bv);
    if (kind == ExprKind::Or)
      return MakeConst(av | bv);
    if (kind == ExprKind::Xor)
      return MakeConst(av ^ bv);
  }

  if (kind == ExprKind::And) {
    if (a->kind == ExprKind::Const) {
      if (!a->cval) {
        changed = true;
        return MakeConst(false);
      }
      changed = true;
      return b;
    }
    if (b->kind == ExprKind::Const) {
      if (!b->cval) {
        changed = true;
        return MakeConst(false);
      }
      changed = true;
      return a;
    }
    if (ExprEquals(a, b)) {
      changed = true;
      return a;
    }
  }

  if (kind == ExprKind::Or) {
    if (a->kind == ExprKind::Const) {
      if (a->cval) {
        changed = true;
        return MakeConst(true);
      }
      changed = true;
      return b;
    }
    if (b->kind == ExprKind::Const) {
      if (b->cval) {
        changed = true;
        return MakeConst(true);
      }
      changed = true;
      return a;
    }
    if (ExprEquals(a, b)) {
      changed = true;
      return a;
    }
  }

  if (kind == ExprKind::Xor) {
    if (a->kind == ExprKind::Const) {
      if (!a->cval) {
        changed = true;
        return b;
      }
      changed = true;
      return MakeUnary(ExprKind::Not, b);
    }
    if (b->kind == ExprKind::Const) {
      if (!b->cval) {
        changed = true;
        return a;
      }
      changed = true;
      return MakeUnary(ExprKind::Not, a);
    }
    if (ExprEquals(a, b)) {
      changed = true;
      return MakeConst(false);
    }
  }

  if (a.get() != e->a.get() || b.get() != e->b.get())
    return MakeBinary(kind, a, b);

  return e;
}

static ExprPtr Simplify(const ExprPtr &e, bool &changed) {
  if (!e)
    return e;
  switch (e->kind) {
  case ExprKind::Ident:
  case ExprKind::Const:
    return e;
  case ExprKind::Not:
    return SimplifyNot(e, changed);
  case ExprKind::And:
  case ExprKind::Or:
  case ExprKind::Xor:
    return SimplifyBinary(e, changed);
  }
  return e;
}

static Env BuildEnv(const std::vector<Parser::Assign> &assigns) {
  Env env;
  for (const auto &a : assigns) {
    if (!a.rhs)
      continue;
    if (a.rhs->kind == ExprKind::Const)
      env.consts[a.lhs] = a.rhs->cval;
    else if (a.rhs->kind == ExprKind::Ident)
      env.alias[a.lhs] = a.rhs->ident;
  }

  for (auto &kv : env.alias) {
    if (auto c = ResolveConst(env, kv.first); c.has_value())
      env.consts[kv.first] = *c;
  }

  return env;
}

static bool OptimizeModule(Parser::Module &m) {
  bool anyChanged = false;
  bool changed = true;
  for (int iter = 0; iter < 200 && changed; iter++) {
    changed = false;
    Env env = BuildEnv(m.assigns);
    for (auto &as : m.assigns) {
      bool csub = false;
      ExprPtr sub = Substitute(as.rhs, env, csub);
      bool csimp = false;
      ExprPtr simp = Simplify(sub, csimp);
      if (!ExprEquals(as.rhs, simp)) {
        as.rhs = std::move(simp);
        changed = true;
        anyChanged = true;
      } else if (csub || csimp) {
        as.rhs = std::move(simp);
        changed = true;
        anyChanged = true;
      }
    }
  }
  return anyChanged;
}

static std::string EmitModule(const Parser::Module &m) {
  std::ostringstream out;
  out << "module " << m.name << "(";
  for (size_t i = 0; i < m.ports.size(); i++) {
    if (i)
      out << ", ";
    out << m.ports[i];
  }
  out << ");\n";

  auto emitDeclKind = [&](Parser::Decl::Kind kind, const char *kw) {
    std::vector<std::string> names;
    for (const auto &d : m.decls) {
      if (d.kind != kind)
        continue;
      names.insert(names.end(), d.names.begin(), d.names.end());
    }
    if (names.empty())
      return;
    out << "  " << kw << " ";
    for (size_t i = 0; i < names.size(); i++) {
      if (i)
        out << ", ";
      out << names[i];
    }
    out << ";\n";
  };

  emitDeclKind(Parser::Decl::Kind::Input, "input");
  emitDeclKind(Parser::Decl::Kind::Output, "output");
  emitDeclKind(Parser::Decl::Kind::Wire, "wire");

  for (const auto &a : m.assigns) {
    out << "  assign " << a.lhs << " = " << ExprToString(a.rhs) << ";\n";
  }

  out << "endmodule\n";
  return out.str();
}

static std::string ReadAll(std::istream &in) {
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

static std::string StripWs(const std::string &s) {
  std::string r;
  r.reserve(s.size());
  for (char c : s) {
    if (!std::isspace(static_cast<unsigned char>(c)))
      r.push_back(c);
  }
  return r;
}

static int SelfTest() {
  struct Case {
    std::string in;
    std::string out;
  };

  std::vector<Case> cases;
  cases.push_back(Case{
      "module m(a,y);\ninput a;\noutput y;\nassign y = 1'b1 & a;\nendmodule\n",
      "module m(a, y);\n  input a;\n  output y;\n  assign y = a;\nendmodule\n"});
  cases.push_back(Case{
      "module m(a,y);\ninput a;\noutput y;\nwire w;\nassign w = a & 1'b1;\nassign y = w & 1'b0;\nendmodule\n",
      "module m(a, y);\n  input a;\n  output y;\n  wire w;\n  assign w = a;\n  assign y = 1'b0;\nendmodule\n"});
  cases.push_back(Case{
      "module m(a,y);\ninput a;\noutput y;\nassign y = a ^ 1'b1;\nendmodule\n",
      "module m(a, y);\n  input a;\n  output y;\n  assign y = ~a;\nendmodule\n"});
  cases.push_back(Case{
      "module m(a,b,y);\ninput a;\ninput b;\noutput y;\nwire w;\nassign w = 1'b0;\nassign y = w | (a & b);\nendmodule\n",
      "module m(a, b, y);\n  input a, b;\n  output y;\n  wire w;\n  assign w = 1'b0;\n  assign y = a & b;\nendmodule\n"});

  for (size_t i = 0; i < cases.size(); i++) {
    Parser p(cases[i].in);
    Parser::Module m = p.ParseModule();
    OptimizeModule(m);
    std::string got = EmitModule(m);
    if (StripWs(got) != StripWs(cases[i].out)) {
      std::cerr << "selftest failed case " << i << "\n";
      std::cerr << "got:\n" << got << "\n";
      std::cerr << "expected:\n" << cases[i].out << "\n";
      return 1;
    }
  }

  return 0;
}

} // namespace verilog_opt

int main(int argc, char **argv) {
  try {
    if (argc >= 2 && std::string(argv[1]) == "--selftest")
      return verilog_opt::SelfTest();

    std::string input;
    if (argc >= 2) {
      std::ifstream in(argv[1], std::ios::binary);
      if (!in)
        throw std::runtime_error("failed to open input file");
      input = verilog_opt::ReadAll(in);
    } else {
      input = verilog_opt::ReadAll(std::cin);
    }

    verilog_opt::Parser p(input);
    verilog_opt::Parser::Module m = p.ParseModule();
    verilog_opt::OptimizeModule(m);
    std::string output = verilog_opt::EmitModule(m);

    if (argc >= 3) {
      std::ofstream out(argv[2], std::ios::binary);
      if (!out)
        throw std::runtime_error("failed to open output file");
      out << output;
    } else {
      std::cout << output;
    }
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
  }
}


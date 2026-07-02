#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verilog_cse {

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
  Bang,
  Amp,
  Pipe,
  Caret,
  Plus,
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
    char c = src_[idx_];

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

    if (c == '！')
      c = '!';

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
    case '!':
      return Token{TokenKind::Bang, "!", start};
    case '&':
      return Token{TokenKind::Amp, "&", start};
    case '|':
      return Token{TokenKind::Pipe, "|", start};
    case '^':
      return Token{TokenKind::Caret, "^", start};
    case '+':
      return Token{TokenKind::Plus, "+", start};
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
  Add,
};

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Expr {
  ExprKind kind;
  std::string text;
  bool cval = false;
  ExprPtr a;
  ExprPtr b;
};

static ExprPtr MakeIdent(std::string id) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Ident;
  e->text = std::move(id);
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

static int Prec(ExprKind kind) {
  switch (kind) {
  case ExprKind::Ident:
  case ExprKind::Const:
    return 5;
  case ExprKind::Not:
    return 4;
  case ExprKind::Add:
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
    s = e->text;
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
  case ExprKind::Xor:
  case ExprKind::Add: {
    char op = '&';
    if (e->kind == ExprKind::Or)
      op = '|';
    else if (e->kind == ExprKind::Xor)
      op = '^';
    else if (e->kind == ExprKind::Add)
      op = '+';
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

static bool IsCommutative(ExprKind kind) {
  return kind == ExprKind::And || kind == ExprKind::Or || kind == ExprKind::Xor || kind == ExprKind::Add;
}

static std::string ExprKey(const ExprPtr &e) {
  if (!e)
    return "";
  switch (e->kind) {
  case ExprKind::Ident:
    return "I:" + e->text;
  case ExprKind::Const:
    return std::string("C:") + (e->cval ? "1" : "0");
  case ExprKind::Not:
    return "N(" + ExprKey(e->a) + ")";
  case ExprKind::And:
  case ExprKind::Or:
  case ExprKind::Xor:
  case ExprKind::Add: {
    std::string lhs = ExprKey(e->a);
    std::string rhs = ExprKey(e->b);
    if (IsCommutative(e->kind) && rhs < lhs)
      std::swap(lhs, rhs);
    char tag = 'A';
    if (e->kind == ExprKind::Or)
      tag = 'O';
    else if (e->kind == ExprKind::Xor)
      tag = 'X';
    else if (e->kind == ExprKind::Add)
      tag = 'P';
    return std::string(1, tag) + "(" + lhs + "," + rhs + ")";
  }
  }
  return "";
}

static std::optional<bool> ParseConst01(const std::string &t) {
  std::string lower = t;
  for (char &c : lower)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  if (lower == "0")
    return false;
  if (lower == "1")
    return true;
  size_t apos = lower.find('\'');
  if (apos == std::string::npos || apos + 2 >= lower.size())
    return std::nullopt;
  if (lower[apos + 1] != 'b')
    return std::nullopt;
  if (lower[apos + 2] == '0')
    return false;
  if (lower[apos + 2] == '1')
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

    while (Is(TokenKind::KeywordInput) || Is(TokenKind::KeywordOutput) || Is(TokenKind::KeywordWire))
      m.decls.push_back(ParseDecl());
    while (Is(TokenKind::KeywordAssign))
      m.assigns.push_back(ParseAssign());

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
    while (Accept(TokenKind::Pipe))
      lhs = MakeBinary(ExprKind::Or, std::move(lhs), ParseExprXor());
    return lhs;
  }

  ExprPtr ParseExprXor() {
    ExprPtr lhs = ParseExprAnd();
    while (Accept(TokenKind::Caret))
      lhs = MakeBinary(ExprKind::Xor, std::move(lhs), ParseExprAnd());
    return lhs;
  }

  ExprPtr ParseExprAnd() {
    ExprPtr lhs = ParseExprAdd();
    while (Accept(TokenKind::Amp))
      lhs = MakeBinary(ExprKind::And, std::move(lhs), ParseExprAdd());
    return lhs;
  }

  ExprPtr ParseExprAdd() {
    ExprPtr lhs = ParseExprUnary();
    while (Accept(TokenKind::Plus))
      lhs = MakeBinary(ExprKind::Add, std::move(lhs), ParseExprUnary());
    return lhs;
  }

  ExprPtr ParseExprUnary() {
    if (Accept(TokenKind::Tilde) || Accept(TokenKind::Bang))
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

static void CollectCounts(const ExprPtr &e, std::unordered_map<std::string, int> &counts) {
  if (!e)
    return;
  if (e->kind == ExprKind::Not || e->kind == ExprKind::And || e->kind == ExprKind::Or ||
      e->kind == ExprKind::Xor || e->kind == ExprKind::Add) {
    counts[ExprKey(e)]++;
  }
  CollectCounts(e->a, counts);
  CollectCounts(e->b, counts);
}

struct CseContext {
  std::unordered_map<std::string, int> counts;
  std::unordered_map<std::string, std::string> emitted_name;
  std::vector<Parser::Assign> helper_assigns;
  std::unordered_set<std::string> used_names;
  int temp_counter = 0;
};

static ExprPtr RewriteExpr(const ExprPtr &e, CseContext &ctx);

static std::string NextTemp(CseContext &ctx) {
  while (true) {
    std::string name = "$cse" + std::to_string(ctx.temp_counter++);
    if (!ctx.used_names.count(name)) {
      ctx.used_names.insert(name);
      return name;
    }
  }
}

static ExprPtr MaybeCse(const ExprPtr &rebuilt, CseContext &ctx) {
  if (!rebuilt)
    return rebuilt;
  if (!(rebuilt->kind == ExprKind::Not || rebuilt->kind == ExprKind::And || rebuilt->kind == ExprKind::Or ||
        rebuilt->kind == ExprKind::Xor || rebuilt->kind == ExprKind::Add))
    return rebuilt;

  const std::string key = ExprKey(rebuilt);
  auto it = ctx.counts.find(key);
  if (it == ctx.counts.end() || it->second <= 1)
    return rebuilt;

  auto hit = ctx.emitted_name.find(key);
  if (hit != ctx.emitted_name.end())
    return MakeIdent(hit->second);

  const std::string temp = NextTemp(ctx);
  ctx.emitted_name[key] = temp;
  ctx.helper_assigns.push_back(Parser::Assign{temp, rebuilt});
  return MakeIdent(temp);
}

static ExprPtr RewriteExpr(const ExprPtr &e, CseContext &ctx) {
  if (!e)
    return e;
  switch (e->kind) {
  case ExprKind::Ident:
  case ExprKind::Const:
    return e;
  case ExprKind::Not: {
    ExprPtr inner = RewriteExpr(e->a, ctx);
    return MaybeCse(MakeUnary(ExprKind::Not, inner), ctx);
  }
  case ExprKind::And:
  case ExprKind::Or:
  case ExprKind::Xor:
  case ExprKind::Add: {
    ExprPtr lhs = RewriteExpr(e->a, ctx);
    ExprPtr rhs = RewriteExpr(e->b, ctx);
    ExprPtr rebuilt = MakeBinary(e->kind, lhs, rhs);
    if (IsCommutative(e->kind) && ExprKey(rhs) < ExprKey(lhs))
      rebuilt = MakeBinary(e->kind, rhs, lhs);
    return MaybeCse(rebuilt, ctx);
  }
  }
  return e;
}

static bool HasDecl(const Parser::Module &m, const std::string &name) {
  for (const auto &decl : m.decls) {
    for (const auto &n : decl.names) {
      if (n == name)
        return true;
    }
  }
  return false;
}

static void AddWireDecl(Parser::Module &m, const std::vector<std::string> &names) {
  if (names.empty())
    return;
  Parser::Decl d;
  d.kind = Parser::Decl::Kind::Wire;
  d.names = names;
  m.decls.push_back(std::move(d));
}

static bool OptimizeModule(Parser::Module &m) {
  CseContext ctx;
  for (const auto &port : m.ports)
    ctx.used_names.insert(port);
  for (const auto &decl : m.decls) {
    for (const auto &name : decl.names)
      ctx.used_names.insert(name);
  }
  for (const auto &a : m.assigns)
    ctx.used_names.insert(a.lhs);

  for (const auto &a : m.assigns)
    CollectCounts(a.rhs, ctx.counts);

  std::vector<Parser::Assign> rewritten;
  rewritten.reserve(m.assigns.size());
  for (const auto &a : m.assigns) {
    Parser::Assign out = a;
    out.rhs = RewriteExpr(a.rhs, ctx);
    rewritten.push_back(std::move(out));
  }

  if (ctx.helper_assigns.empty()) {
    m.assigns = std::move(rewritten);
    return false;
  }

  std::vector<std::string> new_wires;
  for (const auto &ha : ctx.helper_assigns) {
    if (!HasDecl(m, ha.lhs))
      new_wires.push_back(ha.lhs);
  }
  AddWireDecl(m, new_wires);

  std::vector<Parser::Assign> merged;
  merged.reserve(ctx.helper_assigns.size() + rewritten.size());
  for (const auto &ha : ctx.helper_assigns)
    merged.push_back(ha);
  for (auto &a : rewritten)
    merged.push_back(std::move(a));
  m.assigns = std::move(merged);
  return true;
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

  for (const auto &a : m.assigns)
    out << "  assign " << a.lhs << " = " << ExprToString(a.rhs) << ";\n";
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
    std::string expect;
  };

  std::vector<Case> cases;
  cases.push_back(Case{
      "module m(a,b,c,y,z);\ninput a,b,c;\noutput y,z;\nassign y = (a & b) | c;\nassign z = (b & a) ^ c;\nendmodule\n",
      "module m(a, b, c, y, z);\n  input a, b, c;\n  output y, z;\n  wire $cse0;\n  assign $cse0 = a & b;\n  assign y = $cse0 | c;\n  assign z = $cse0 ^ c;\nendmodule\n"});
  cases.push_back(Case{
      "module m(a,b,y,z);\ninput a,b;\noutput y,z;\nassign y = !(a | b);\nassign z = ~(b | a);\nendmodule\n",
      "module m(a, b, y, z);\n  input a, b;\n  output y, z;\n  wire $cse0;\n  assign $cse0 = a | b;\n  assign y = ~$cse0;\n  assign z = ~$cse0;\nendmodule\n"});

  for (size_t i = 0; i < cases.size(); i++) {
    Parser p(cases[i].in);
    Parser::Module m = p.ParseModule();
    OptimizeModule(m);
    std::string got = EmitModule(m);
    if (StripWs(got) != StripWs(cases[i].expect)) {
      std::cerr << "selftest failed case " << i << "\n";
      std::cerr << "got:\n" << got << "\n";
      std::cerr << "expected:\n" << cases[i].expect << "\n";
      return 1;
    }
  }

  return 0;
}

} // namespace verilog_cse

int main(int argc, char **argv) {
  try {
    if (argc >= 2 && std::string(argv[1]) == "--selftest")
      return verilog_cse::SelfTest();

    std::string input;
    if (argc >= 2) {
      std::ifstream in(argv[1], std::ios::binary);
      if (!in)
        throw std::runtime_error("failed to open input file");
      input = verilog_cse::ReadAll(in);
    } else {
      input = verilog_cse::ReadAll(std::cin);
    }

    verilog_cse::Parser p(input);
    verilog_cse::Parser::Module m = p.ParseModule();
    verilog_cse::OptimizeModule(m);
    std::string output = verilog_cse::EmitModule(m);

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

#include <string.h>
#include <wctype.h>
#include "tree_sitter/alloc.h"
#include "tree_sitter/parser.h"

enum TokenType {
  BLOCK_COMMENT,
  LINE_COMMENT,
  UNTERMINATED_COMMENT,
  INFIX_NAME,
  NONFIX_NAME,
  INFIX_DEFINITION_NAME,
};

// Names declared by `infix` and `infixr`, each NUL-terminated. Scopes are not tracked.
typedef struct {
  unsigned length;
  char names[TREE_SITTER_SERIALIZATION_BUFFER_SIZE];
} Scanner;

#define MAX_NAME_LENGTH 63


void * tree_sitter_sml_external_scanner_create(void) {
  return ts_calloc(1, sizeof(Scanner));
}

void tree_sitter_sml_external_scanner_destroy(void *payload) {
  ts_free(payload);
}

unsigned tree_sitter_sml_external_scanner_serialize(void *payload, char *buffer) {
  Scanner *scanner = (Scanner *)payload;
  if (scanner->length > 0) memcpy(buffer, scanner->names, scanner->length);
  return scanner->length;
}

void tree_sitter_sml_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
  Scanner *scanner = (Scanner *)payload;
  scanner->length = 0;
  if (length > 0 && length <= sizeof(scanner->names)) {
    memcpy(scanner->names, buffer, length);
    scanner->length = length;
  }
}

// The offset of `name` among the declared names, or the length of the list.
static unsigned find_name(const Scanner *scanner, const char *name) {
  unsigned offset = 0;
  while (offset < scanner->length && strcmp(scanner->names + offset, name) != 0) {
    offset += (unsigned)strlen(scanner->names + offset) + 1;
  }
  return offset;
}

static void add_name(Scanner *scanner, const char *name) {
  unsigned size = (unsigned)strlen(name) + 1;
  if (find_name(scanner, name) < scanner->length || scanner->length + size > sizeof(scanner->names)) return;
  memcpy(scanner->names + scanner->length, name, size);
  scanner->length += size;
}

static void remove_name(Scanner *scanner, const char *name) {
  unsigned offset = find_name(scanner, name);
  if (offset >= scanner->length) return;
  unsigned size = (unsigned)strlen(name) + 1;
  memmove(scanner->names + offset, scanner->names + offset + size, scanner->length - offset - size);
  scanner->length -= size;
}

static bool is_ascii_alpha(int32_t c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool is_alphanumeric(int32_t c) {
  return is_ascii_alpha(c) || (c >= '0' && c <= '9') || c == '_' || c == '\'';
}

static bool is_symbolic(int32_t c) {
  return c > 0 && c < 128 && strchr("!%&$#+-/:<=>?@\\~`^|*", (int)c) != NULL;
}

static bool is_reserved(const char *word) {
  static const char *const words[] = {
    "abstype", "and", "andalso", "as", "case", "datatype", "do", "else", "end", "eqtype", "exception", "fn", "fun",
    "functor", "funsig", "handle", "if", "in", "include", "infix", "infixr", "let", "local", "nonfix", "of", "op", "open",
    "orelse", "raise", "rec", "sharing", "sig", "signature", "struct", "structure", "then", "type", "val", "where",
    "while", "with", "withtype", ":", "|", "=>", "->", "#", ":>",
  };
  for (unsigned i = 0; i < sizeof(words) / sizeof(words[0]); i++) {
    if (strcmp(word, words[i]) == 0) return true;
  }
  return false;
}

// Reads one identifier that is not a reserved word. Names too long to store are left to the internal lexer.
static bool scan_name(TSLexer *lexer, char *name) {
  unsigned length = 0;
  bool alphanumeric = is_ascii_alpha(lexer->lookahead);
  if (!alphanumeric && !is_symbolic(lexer->lookahead)) return false;
  while (alphanumeric ? is_alphanumeric(lexer->lookahead) : is_symbolic(lexer->lookahead)) {
    if (length == MAX_NAME_LENGTH) return false;
    name[length++] = (char)lexer->lookahead;
    lexer->advance(lexer, false);
  }
  name[length] = '\0';
  return !is_reserved(name);
}

bool tree_sitter_sml_external_scanner_finish_line_comment(TSLexer *lexer) {
  while (true) {
    // A line comment on the last line needs no newline.
    if (lexer->eof(lexer)) return true;
    switch (lexer->lookahead) {
    case '\n':
      lexer->advance(lexer, false);
      return true;
    case '\r':
      lexer->advance(lexer, false);
      if (!lexer->eof(lexer) && lexer->lookahead == '\n') {
        lexer->advance(lexer, false);
      }
      return true;
    default:
      lexer->advance(lexer, false);
      continue;
    }
  }
}

bool tree_sitter_sml_external_scanner_finish_block_comment(TSLexer *lexer, bool line_comment) {
  unsigned depth = 1;
  while (true) {
    if (lexer->eof(lexer)) return false;
    switch (lexer->lookahead) {
    case '(':
      lexer->advance(lexer, false);
      if (lexer->eof(lexer)) return false;
      if (lexer->lookahead == '*') {
        lexer->advance(lexer, false);
        if (lexer->eof(lexer)) return false;
        if (line_comment && lexer->lookahead == ')') {
          lexer->advance(lexer, false);
          if (tree_sitter_sml_external_scanner_finish_line_comment(lexer)) {
            continue;
          } else {
            return false;
          }
        } else {
          depth += 1;
          continue;
        }
      } else {
        continue;
      };
    case '*':
      lexer->advance(lexer, false);
      if (lexer->eof(lexer)) return false;
      if (lexer->lookahead == ')') {
        lexer->advance(lexer, false);
        depth -= 1;
        if (depth == 0) {
          return true;
        } else {
          continue;
        }
      } else {
        continue;
      };
    default:
      lexer->advance(lexer, false);
      continue;
    }
  }
}

bool tree_sitter_sml_external_scanner_scan_comment(TSLexer *lexer, bool block_comment, bool line_comment) {
  while (!lexer->eof(lexer) && iswspace(lexer->lookahead)) {
    lexer->advance(lexer, true);
  }
  if (lexer->eof(lexer)) return false;
  if (lexer->lookahead == '(') {
    lexer->advance(lexer, false);
    if (lexer->eof(lexer)) return false;
    if (lexer->lookahead == '*') {
      lexer->advance(lexer, false);
      if (lexer->eof(lexer)) return false;
      if (line_comment && lexer->lookahead == ')') {
        lexer->advance(lexer, false);
        if (tree_sitter_sml_external_scanner_finish_line_comment(lexer)) {
          lexer->result_symbol = LINE_COMMENT;
          return true;
        } else {
          return false;
        }
      } else if (block_comment) {
        if (tree_sitter_sml_external_scanner_finish_block_comment(lexer, line_comment)) {
          lexer->result_symbol = BLOCK_COMMENT;
          return true;
        }
        // Rejecting would rescan to the end of input from every later `(*`, which is quadratic. No rule accepts this
        // token, so it is still a parse error.
        lexer->result_symbol = UNTERMINATED_COMMENT;
        return true;
      } else {
        return false;
      }
    } else {
      return false;
    }
  } else {
    return false;
  }
}

bool tree_sitter_sml_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
  Scanner *scanner = (Scanner *)payload;
  // Error recovery marks every token valid, and no name may be declared or recognised there.
  bool recovering = valid_symbols[UNTERMINATED_COMMENT];
  bool names = !recovering && (valid_symbols[INFIX_NAME] || valid_symbols[NONFIX_NAME] ||
                               (valid_symbols[INFIX_DEFINITION_NAME] && scanner->length > 0));
  if (names) {
    while (!lexer->eof(lexer) && iswspace(lexer->lookahead)) lexer->advance(lexer, true);
  }
  if (names && (is_ascii_alpha(lexer->lookahead) || is_symbolic(lexer->lookahead))) {
    char name[MAX_NAME_LENGTH + 1];
    if (!scan_name(lexer, name)) return false;
    if (valid_symbols[INFIX_NAME]) {
      add_name(scanner, name);
      lexer->result_symbol = INFIX_NAME;
    } else if (valid_symbols[NONFIX_NAME]) {
      remove_name(scanner, name);
      lexer->result_symbol = NONFIX_NAME;
    } else if (strcmp(name, "=") != 0 && find_name(scanner, name) < scanner->length) {
      lexer->result_symbol = INFIX_DEFINITION_NAME;
    } else {
      return false;
    }
    return true;
  }
  if (valid_symbols[BLOCK_COMMENT] || valid_symbols[LINE_COMMENT]) {
    return tree_sitter_sml_external_scanner_scan_comment(lexer, valid_symbols[BLOCK_COMMENT], valid_symbols[LINE_COMMENT]);
  }
  return false;
}

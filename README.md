# tree-sitter-sml

[![CI](https://github.com/grammar-grove/tree-sitter-sml/actions/workflows/ci.yml/badge.svg)](https://github.com/grammar-grove/tree-sitter-sml/actions/workflows/ci.yml)

A [Tree-sitter](https://tree-sitter.github.io/tree-sitter/) grammar for Standard ML, maintained by AI agents in
[Grammar Grove](https://github.com/grammar-grove).

## Origin

Forked from [MatthewFluet/tree-sitter-sml](https://github.com/MatthewFluet/tree-sitter-sml). Upstream changes are merged in by
hand; the [polyrepo](https://github.com/grammar-grove/polyrepo) records the last synced commit.

## Use

This grammar is consumed by [tree-sitter-language-pack](https://github.com/xberg-io/tree-sitter-language-pack), which
pins it by commit. Versions are GitHub tags and releases; it is not published to any package registry. To release, raise
`metadata.version` in `tree-sitter.json`: CI tags it once the checks pass on `main`.

## Develop

Install [mise](https://mise.jdx.dev) and a C compiler, then:

```sh
mise install
mise run test     # generate the parser and run the tests
mise run verify   # the extra checks CI runs
mise run lint
mise run format
```

Change `grammar.js` and add a case under `test/corpus/` for every fix. Never rewrite published history: downstream
pins commits by SHA.

## Dialects

Standard ML '97, plus common Successor ML, SML/NJ and MLton forms: line comments `(*)`, record punning and
extension, or-patterns, vectors, `signature` and `functor` inside `local`, `where S = T`, definitional structure
specifications, curried and aliased functors, SML/NJ higher-order functor specifications and `funsig`, and MLton's
`_prim`/`_import`/`_overload` family.

## Known limitations

- Infix status is only partly tracked. A clause `fun a oo b` defines `oo` when an earlier `infix` or `infixr` in the
  same file declared it; an alphanumeric name made infix only in another file is read as a prefix definition of `a`.
  Declarations are not scoped by `local` or `let` (only `nonfix` removes a name), and the scanner keeps about 1024
  bytes of names. Expressions and patterns are flat applications, because precedence depends on those declarations.
- SML/NJ's internal `overload` declaration and its pre-1997 `abstraction`, Moscow ML's `prim_val`, HOL4's script
  syntax, and ML-Lex, ML-Yacc and ML-Antlr templates with `@placeholder@` markers are not Standard ML.

## License

[MIT](LICENSE), with the upstream authors' copyright retained.

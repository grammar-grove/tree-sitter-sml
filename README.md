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
specifications, curried and aliased functors, and MLton's `_prim`/`_import`/`_overload` family.

## Known limitations

- Infix status is not tracked, because `infix` declarations change how later code groups. Expressions and patterns
  are flat applications, and a clause defining an alphanumeric infix function (`fun a oo b`) is read as a prefix
  definition of `a`. Symbolic operators (`fun a ++ b`) are recognised.
- SML/NJ higher-order functor specifications (`functor F (...) : SIG` inside a signature) and `funsig` are not
  parsed: they are a module system of their own, used by very little code.
- SML/NJ's internal `overload` declaration, and ML-Lex, ML-Yacc and ML-Antlr templates with `@placeholder@`
  markers, are not Standard ML.

## License

[MIT](LICENSE), with the upstream authors' copyright retained.

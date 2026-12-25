structure Shapes =
(*        ^ definition.module *)
struct
  datatype shape = Circle of real | Square of real
  (*       ^ definition.type *)
  (*               ^ definition.constructor *)
  (*                                ^ definition.constructor *)

  type area = real
  (*   ^ definition.type *)

  val pi = 3.14
  (*  ^ definition.variable *)

  fun area (Circle r) = pi * r * r
  (*  ^ definition.function *)
    | area (Square s) = s * s

  fun a <+> b = a
  (*    ^ definition.function *)

  exception NotFound
  (*        ^ definition.constructor *)
end

signature SHAPE =
(*        ^ definition.interface *)
sig
  val area : Shapes.shape -> real
  (*  ^ definition.method *)
end

functor MakeShape (S : SHAPE) =
(*      ^ definition.module *)
struct
  val f = S.area
  (*  ^ definition.variable *)
end

funsig MAKE_SHAPE (S : SHAPE) = sig end
(*     ^ definition.interface *)

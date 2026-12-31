((module M (class C ()))
 (import M)
 (def c (new C ()))
 (c --> nope ()))

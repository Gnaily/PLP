((tmodule A
   (class A (x)
     (method get () (this --> x)))
   (((x REAL)) ((get () REAL))))
 (tmodule B
   (class B (y)
     (method n () (this --> y)))
   (((y REAL)) ((n () REAL))))
 (import A)
 (import B)
 (def one 1.0)
 (def a (new A (one)))
 (a isa B))

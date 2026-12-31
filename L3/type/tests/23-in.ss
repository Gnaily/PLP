((tmodule M
   (class C (x y)
     (method get () (this --> x)))
   (((x REAL) (y REAL)) ((get () REAL))))
 (import M)
 (def one 1.0)
 (new C (one)))

((tmodule M
   (class C (x)
     (method get (d) (this --> x)))
   (((x REAL)) ((get (REAL) REAL))))
 (import M)
 (def one 1.0)
 (def c (new C (one)))
 (def d (c --> get (one)))
 (d + one))

((tmodule M
   (class C (x)
     (method get () (this --> x)))
   (((x REAL)) ((get () REAL))))
 (import M)
 (def one 1.0)
 (def c (new C (one)))
 (def e (c / one))
 e)

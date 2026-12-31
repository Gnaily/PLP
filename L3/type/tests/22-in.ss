((tmodule M
   (class C (x)
     (method get () (this --> x)))
   (((x REAL)) ((get () REAL))))
 (import M)
 (def one 1.0)
 (one isa C))

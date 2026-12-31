((tmodule M
   (class C (x)
     (method get () (this --> x)))
   (((x REAL)) ((get () REAL))))
 (import M)
 (def one 1.0)
 (def c (new C (one)))
 (if0 0.0 (block (def x 5.0) (x = 6.0)) (block (def y 7.0) (y = 8.0)))
 (c --> get ()))

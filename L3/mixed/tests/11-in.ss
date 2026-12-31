((module A
   (class A ()
     (method id (x) x)))
 (tmodule clientX
   (timport A
     (()
      ((id (REAL) (((x REAL)) ())))))
   (class clientX ()
     (method di ()
       (new A ())))
   (()
    ((di () (()
             ((id (REAL) (((x REAL)) ()))))))))
 (import clientX)
 (def x (new clientX ()))
 (def a (x --> di ()))
 (def one 1.0)
 (def atoo (a --> id (one)))
 (atoo --> x))

((tmodule M
   (class P (a)
     (method m () (this --> a)))
   (((a REAL)) ((m () REAL))))
 (import M)
 (def one 1.0)
 (def p (new P (one)))
 (new P (p)))

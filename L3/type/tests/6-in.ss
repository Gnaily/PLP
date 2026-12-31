((tmodule M
   (class C (x)
     (method m () (this --> x)))
   (((x REAL)) ((m () REAL))))
 (import M)
 (def one 1.0)
 (def c (new C (one)))
 (c --> m (one)))

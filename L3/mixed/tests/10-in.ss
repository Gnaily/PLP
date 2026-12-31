((module U
   (class UC ()
     (method m () this)))
 (tmodule MAIN
   (timport U (() ((m () REAL))))
   (class Main ()
     (method main ()
       (def uo (new UC ()))
       (uo --> m ())))
   (() ((main () REAL))))
 (import MAIN)
 (def m (new Main ()))
 (m --> main ()))

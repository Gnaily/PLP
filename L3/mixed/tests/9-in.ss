((module Utilities
   (class UC ()
     (method convert (o) o)))
 (tmodule MAIN
   (timport Utilities
     (() ((convert () REAL) (convert () REAL))))
   (class Main ()
     (method main () 1.0))
   (() ((main () REAL))))
 (import MAIN)
 (def m (new Main ()))
 (m --> main ()))

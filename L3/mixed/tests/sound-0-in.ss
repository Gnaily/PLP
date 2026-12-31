((module Untyped
   (class U ()
     (method m (o) o)))
 (tmodule Typed
   (timport Untyped
     (()
      ((m (REAL) REAL))))
   (class T ()
     (method m (o)
       (o isa U)))
   (()
    ((m ((() ((m (REAL) REAL)))) REAL))))
 (import Typed)
 (timport Untyped
   (()
    ((m (REAL) REAL))))
 (def u (new U ()))
 (def t (new T ()))
 (t --> m (u)))

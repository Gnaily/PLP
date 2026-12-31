((module V
   (class V ()
     (method id (x) x)))
 (module U
   (import V)
   (class U (slot)
     (method spoilt ()
       (this --> slot = (new V ()))
       0.0)
     (method slotOf ()
       (this --> slot))))
 (timport U
   (((slot REAL))
    ((spoilt () REAL) (slotOf () REAL))))
 (def zero 0.0)
 (def u (new U (zero)))
 (def z (u --> spoilt ()))
 (u --> slot))

((module U (class UC () (method m () 1.0))) (module V (import U) (class VC () (method n () (def u (new UC ())) (u --> m ())))) (timport V (() ((n () REAL)))) (def o (new VC ())) (o --> n ()))

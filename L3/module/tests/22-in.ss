((module M (class C ())) (module K (import M) (class D () (method m (x) (new C (x))))) (import K) (new D ()))

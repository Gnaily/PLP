((def one 1.0)
  (def x 1.0)
  (if0
    (x == x)
    (block
      (def x 2.0)
      (x = (x + one)))
    (x = 0.0))
  x)

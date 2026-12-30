((def x 1.0)
  (if0
    (x == x)
    (block
      (def y 2.0))
    (x = 0.0))
  x)

((def x 0.0)
  (if0
    (x == x)
    (block
      (def y 2.0)
      (x = y))
    (x = 5.0))
  x)

(
  (t = 0.0)
  (n = 0.0)
  (two = 2.0)
  (s = 1.0)
  (while0 t
    (block
      (n = (n + s))
      (if0 (n == two)
        (t = 1.0)
        (t = 0.0)
      )
    )
  )
  n
)

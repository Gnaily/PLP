((def i 0.0)
  (def stop 0.0)
  (def count 0.0)
  (while0
    (i == stop)
    (block
      (def one 1.0)
      (count = (count + one))
      (i = (i + one))))
  count)

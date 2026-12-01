# reals

Arithmetic on real numbers that Foundation programs need next to the language's own: rounding,
bounds, conversions to and from whole numbers, and writing a number as text.

- `Rounded` and `Floor` give whole values; `Whole` drops what follows the point and returns an
  integer.
- `Of` and `OfUnsigned` turn an integer into a real number.
- `Abs`, `Smaller`, `Larger` and `Clamped` cover signs and bounds.
- `Exp` raises e to a power, `Log` is its inverse, and `Sqrt` takes the square root.
- `Bits` and `FromBits` convert between a number and its IEEE 754 bits, as binary formats
  store it.
- `Scan` reads the number at the start of a text as C's `strtod` does in the C locale, and
  tells how many bytes it took.
- `General` writes a number as C's `%.*g` does, with a point whatever the locale.
- `Fixed` writes a number with a set count of digits after the point; `Shortest` writes the
  fewest digits that read back as the same number, as JSON carries it.

## Use

```
dependency reals ^0.1.0 registry foundation
```

```foundation
import reals

fn percentage(now f64, full f64) String {
    reals.Fixed(reals.Clamped(now / full * 100.0, 0.0, 100.0), 0)
}
```

## License

MIT OR Apache-2.0.

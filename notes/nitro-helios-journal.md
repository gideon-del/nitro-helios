# Renderer Rewrite notes

## SSAO (Lessons)

- Make sure to convert the kernel sample loop scale index to a float and also the count to a float before dividing to avoid integer division error

```c++
float(i)/float(count)
```

- Add a depth bias to the ambient occlusion compute shader to avoid self occlusion
- Use a Normal distribution curve to compute the weights for both the bilateral blur and also the occlusion weight in the lighting pass
- Use nearest AO fallback in the lighting pass in case the weights is close to zero.
- Debugging tip i learned,check that the visualization shows the true value before trusting it.

## HiZ (Lessons)

- Make sure to confirm if a cache works and if a gate is blocked (historyValid) check why it's blocked
- Also make sure fields have defaults so as not to cause two fields to be non equal.

## Bloom (Lessons)

- Make use of Karis average to make sure all pixels are weighed well and not overshadowed by one bright pixels;
- Use 13 taps with bilinear sampling to get a blended color set that you can use to perform the Karis average with.
- To save frame time move the combine step into tonemap pass.
- Make sure to have a default set of resources so a pass keeps one layout and pipeline when a feature is off.

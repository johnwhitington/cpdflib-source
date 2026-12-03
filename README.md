cpdflib-source
==============

(Binaries are at http://github.com/coherentgraphics/cpdflib-binary )

Cpdflib is a library version of the Coherent PDF Command Line Tools, which are
available from http://www.coherentpdf.com/

It is distributed under the AGPL - see LICENSE.md. If you are unable to abide
by the terms of the AGPL, you will need a commercial license.

For commercial licenses, email
[contact@coherentgraphics.co.uk](mailto:contact@coherentgraphics.co.uk) or
visit [https://www.coherentpdf.com/](https://www.coherentpdf.com/)

Prerequisites for building:

1. OCaml
2. Dune
3. CamlPDF, same version as cpdflib
4. CPDF, same version as cpdflib

To build, run `dune build`. This makes the static library libcpdf.a and the
dynamic library libcpdf.so. In addition, it builds the cpdflibtest binary using
static linking, and cpdflibtest-withshared using dynamic linking. These contain
tests which exercise every libcpdf function. Run them with `./run`. Use
`./clean` to remove the build products.

When linking against libcpdf.a, you also need the C libraries listed as
native_c_libraries in the output of `ocamlc -config` (e.g. -lpthread -lm).

contact@coherentgraphics.co.uk


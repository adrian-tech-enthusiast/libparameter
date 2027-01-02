# libparameter

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libparameter/actions/workflows/unit-tests.yml) |

A small, safe C library that lists the parameters of a model: each array of weights with its name,
its size and its gradient. A program that trains, saves, copies or compares a neural network needs
one loop then, and never the names of its parts. Two arrays that are swapped by hand compile, run,
and give a worse model. A list can't be swapped.

## Features

- **One block for each array:** its name, such as `layer 0, attention, query, weight`, its values,
  its gradient, how many there are, and whether the weight decay is for it.
- **A list in an array of yours:** every model has one function that fills it, and its answer is how
  many blocks it wrote. A layer lists its own arrays, and a model lists its layers, with the name of
  each part in front.
- **Checked once:** `parameter_check()` finds two blocks with one name, an array that stands in two
  blocks, and a gradient that is missing.
- **Copies:** the values of a model go into another one of the same form, or into one array and
  back, to save them or to keep the best ones.
- **The gradient as a whole:** set it to 0, measure its length over all blocks, and make it shorter
  when it is longer than a limit. No square of a large number becomes infinite on the way.
- **Nothing old after a mistake:** a refused call changes no array. A single number becomes NaN, a
  count 0 and a place `SIZE_MAX`, so no program goes on with the value from before.
- **No count that can't be right:** a count that went below 0 is a very large number. The library
  refuses one that no array can have before it reads the first block.
- **Nothing hidden:** the library asks for no memory, prints nothing, and keeps nothing between two
  calls. Several threads can use it at the same time, each with a model of its own.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| Razvan Pascanu, Tomas Mikolov and Yoshua Bengio, [On the difficulty of training recurrent neural networks](https://arxiv.org/abs/1211.5063) (2013), algorithm 1 | a gradient that is longer than a limit gets the limit as its length, and keeps its direction | `parameter_limit_gradient()` |

What is different:

- **Each number is divided by the largest one before it is squared.** The paper takes the length as
  it is. With this step, the length is right for very large and very small gradients too.
- **A gradient with a NaN or an infinite number** has no length. The library says so, and leaves it
  as it is.

## Requirements

You need a C compiler, such as `gcc` or `clang`. The library uses nothing but C's own library and
its mathematical part.

The build also needs these two, of which it takes only headers. `.github/build.sh` fetches them. A
program that uses libparameter doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.1](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.1) or later | finds the largest number of a gradient, and divides and clears it |
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.3.0) or later | tells whether two arrays share a value |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libparameter/releases). These commands
install version 1.0.4:

1. Download the library and its two headers:

   ```bash
   VERSION=v1.0.4
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libparameter/releases/download/$VERSION/libparameter.so.1 -o /usr/local/lib/libparameter.so.1
   sudo ln -sf libparameter.so.1 /usr/local/lib/libparameter.so
   for header in parameter parameter_status_codes; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libparameter/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libparameter.so
   ```

To put the library into your program instead, link `libparameter.a` from the same release:

```bash
gcc -o my_program my_program.c libparameter.a -lm
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`. It
compiles with `-ffp-contract=off`, so the length of a gradient has the same bits with every
instruction set of a 64-bit x86 machine.

## Usage

### Example 1: a model lists its parameters

This model has two layers. Each layer lists its own arrays, and the model lists its layers. Both
have a public function with the same three parameters and the same answer:

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <parameter.h>

struct layer {
  double weights[6];
  double biases[2];
};

struct model {
  struct layer layers[2];
};

static void collect_layer(struct parameter_collector *collector, void *context) {
  struct layer *layer = context;
  const struct parameter_block weight = {.name = "weight", .values = layer->weights, .count = 6, .takes_decay = true};
  const struct parameter_block bias = {.name = "bias", .values = layer->biases, .count = 2};
  parameter_collect_block(collector, &weight);
  parameter_collect_block(collector, &bias);
}

static size_t layer_list_parameters(struct layer *layer, struct parameter_block *blocks_out, size_t room) {
  return parameter_fill_list(collect_layer, layer, blocks_out, room);
}

static void collect_model(struct parameter_collector *collector, void *context) {
  struct model *model = context;
  for (size_t i = 0; i < 2; i++) {
    struct parameter_part part = parameter_begin_numbered_part(collector, "layer", i);
    part.count = layer_list_parameters(&model->layers[i], part.blocks, part.room);
    parameter_end_part(collector, &part);
  }
}

static size_t model_list_parameters(struct model *model, struct parameter_block *blocks_out, size_t room) {
  return parameter_fill_list(collect_model, model, blocks_out, room);
}

int main(void) {
  struct model model = {.layers = {{.biases = {0.0}}}};
  struct parameter_block blocks[4];
  size_t block_count = model_list_parameters(&model, blocks, 4);
  enum parameter_status status = parameter_check(blocks, block_count);
  if (status != PARAMETER_OK) {
    const char *reason = parameter_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  for (size_t i = 0; i < block_count; i++) {
    printf("%s: %zu values\n", blocks[i].name, blocks[i].count);
  }
  return EXIT_SUCCESS;
}
```

It prints:

```text
layer 0, weight: 6 values
layer 0, bias: 2 values
layer 1, weight: 6 values
layer 1, bias: 2 values
```

The answer is 0 when the call is refused, as for an array that is too small, and every function
refuses a list without a block. So nobody goes on with such a list by mistake. A program that
doesn't know how large the array has to be asks with `NULL` and the room 0.

### Example 2: limit the gradient

A single unlucky example can give a gradient that throws a whole training back. This one has the
length 50, and the limit is 5:

```c
#include <stdio.h>
#include <stdlib.h>
#include <parameter.h>

int main(void) {
  double weights[2] = {0.5, -0.25};
  double gradient[2] = {30.0, -40.0};
  const struct parameter_block block = {.name = "weight", .values = weights, .gradient = gradient, .count = 2};
  double length;
  enum parameter_status status = parameter_limit_gradient(&block, 1, 5.0, &length);
  if (status != PARAMETER_OK) {
    const char *reason = parameter_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("The length was %.1f, and the gradient is (%.1f, %.1f) now.\n", length, gradient[0], gradient[1]);
  return EXIT_SUCCESS;
}
```

It prints:

```text
The length was 50.0, and the gradient is (3.0, -4.0) now.
```

### Example 3: keep the best weights

A training often gets worse again near its end. So a program keeps a copy of the best weights, and
takes them back at the end:

```c
#include <stdio.h>
#include <stdlib.h>
#include <parameter.h>

int main(void) {
  double weights[2] = {0.5, -0.25};
  const struct parameter_block block = {.name = "weight", .values = weights, .count = 2};
  double best[2];
  enum parameter_status status = parameter_copy_to_array(&block, 1, best, 2);
  if (status != PARAMETER_OK) {
    const char *reason = parameter_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  weights[0] = 99.0; // The training goes on, and gets worse.
  status = parameter_copy_from_array(&block, 1, best, 2);
  if (status != PARAMETER_OK) {
    const char *reason = parameter_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }
  printf("The best weights are back: %.2f and %.2f.\n", weights[0], weights[1]);
  return EXIT_SUCCESS;
}
```

It prints:

```text
The best weights are back: 0.50 and -0.25.
```

A program doesn't know the number of the values in a larger model. `parameter_count_values()` tells
it.

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lparameter
```

## API

Each function is described in its header. These ones of [`include/parameter.h`](include/parameter.h)
are for a program that uses a model:

| Function | What it does |
|---|---|
| `enum parameter_status parameter_check(const struct parameter_block *blocks, size_t block_count)` | tells whether a list is complete, once for each new list |
| `enum parameter_status parameter_count_values(const struct parameter_block *blocks, size_t block_count, size_t *value_count_out)` | counts the values of all blocks |
| `bool parameter_has_block(const char *name, const struct parameter_block *blocks, size_t block_count, size_t *place_out)` | tells whether there is a block with this name, and where |
| `bool parameter_are_alike(const struct parameter_block *first, size_t first_count, const struct parameter_block *second, size_t second_count)` | tells whether two lists have the same names and sizes in the same order |
| `enum parameter_status parameter_copy_values(const struct parameter_copy *copy)` | copies the values of one model into another one |
| `enum parameter_status parameter_copy_to_array(const struct parameter_block *blocks, size_t block_count, double *values_out, size_t value_count)` | copies all values into one array |
| `enum parameter_status parameter_copy_from_array(const struct parameter_block *blocks, size_t block_count, const double *values, size_t value_count)` | copies them back into the model |
| `enum parameter_status parameter_clear_gradient(const struct parameter_block *blocks, size_t block_count)` | sets the gradient to 0 |
| `enum parameter_status parameter_measure_gradient(const struct parameter_block *blocks, size_t block_count, double *length_out)` | gives the length of the gradient over all blocks |
| `enum parameter_status parameter_limit_gradient(const struct parameter_block *blocks, size_t block_count, double limit, double *length_out)` | makes a gradient that is too long as long as the limit |

And these ones are for a library whose model makes a list:

| Function | What it does |
|---|---|
| `size_t parameter_fill_list(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t room)` | fills the array of the program with the list of a model, and gives the number of its blocks |
| `enum parameter_status parameter_check_collection(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t room)` | does the same, and says what is wrong with a model that is refused: for the test of the library |
| `void parameter_collect_block(struct parameter_collector *collector, const struct parameter_block *block)` | adds one array |
| `struct parameter_part parameter_begin_part(const struct parameter_collector *collector, const char *name)` | begins a part that lists its own blocks, such as a layer |
| `struct parameter_part parameter_begin_numbered_part(const struct parameter_collector *collector, const char *name, size_t number)` | the same for one of several equal parts, such as `layer 0` |
| `void parameter_end_part(struct parameter_collector *collector, const struct parameter_part *part)` | adds the blocks of the part, with its name in front |
| `void parameter_mark_without_effect(struct parameter_collector *collector, const char *name)` | says that no loss depends on a block |

[`include/parameter_status_codes.h`](include/parameter_status_codes.h) has every answer, and
`parameter_status_text()`, which gives the sentence for one.

**Whoever has the list can change the model.** A function that only reads a list takes it as const,
and the numbers behind it aren't. So a model lists its parameters only for somebody who may change
it.

## How it is built

The library has five parts, one file each in `src/`:

| File | Its part |
|---|---|
| `collector.c` | how a model makes its list, with the name of each part in front |
| `list.c` | the questions about a list: whether it is complete, how many values it has, where a block is, and whether two lists are alike |
| `values.c` | the copies of the values |
| `gradient.c` | the length of a gradient, and its limit |
| `status_codes.c` | the sentence for each answer |

A list goes this way:

1. The program gives its array to the function of the model, which gives it to
   `parameter_fill_list()` with the model's collecting function.
2. `parameter_fill_list()` calls that function two times: once to count the blocks, and once to
   write them. So an array that is too small is refused before anything is written.
3. The collecting function adds each array with `parameter_collect_block()`. For each layer,
   `parameter_begin_numbered_part()` gives the rest of the array, the layer writes its own blocks
   there, and `parameter_end_part()` puts `layer 0, ` in front of their names.
4. The first mistake stays in the collector, and nothing is added after it. So the collecting
   function looks at no status, and the program gets the answer 0.
5. The program calls `parameter_check()` once. Every other function looks only at the pointers and
   the sizes before it starts, because it may be called for each step of a training.

`parameter_limit_gradient()` goes over the gradient two times: for its largest number, and for the
sum of the squares. Only a gradient that is too long is written, in a third round.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE). You may use, change and pass on the library, also in a program that
is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have to stay with it, and a
file that you change has to say so.

To credit the library, name it with its author and its address:

> libparameter by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libparameter

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>

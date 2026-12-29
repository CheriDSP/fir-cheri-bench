#include "common/test_helpers.h"
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __CHERI_PURE_CAPABILITY__
#include "../fir.h"
#include <cheriintrin.h>
#include <errno.h>
#include <signal.h>
#include <string.h>

static volatile sig_atomic_t expected_si_code;

static void sigprot_handler(int sig, siginfo_t *info, void *context) {
  (void)context;

  if (sig == SIGPROT && info != NULL &&
      info->si_code == (int)expected_si_code) {
    _exit(0);
  }
  _exit(1);
}

static void expect_sigprot(int expected_code, void (*trigger)(void *),
                           void *context) {
  expected_si_code = expected_code;

  pid_t pid = fork();
  REQUIRE(pid >= 0);

  if (pid == 0) {
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = sigprot_handler;
    action.sa_flags = SA_SIGINFO;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGPROT, &action, NULL) != 0) {
      _exit(2);
    }

    trigger(context); // should trigger the sigprot_handler which would return
                      // either 0 or 1 exit code
    _exit(3); // occurs only if line above didn't trigger the signal handler
  }

  int child_status = 0;
  pid_t waited;
  do {
    waited = waitpid(pid, &child_status, 0);
  } while (waited < 0 && errno == EINTR);

  REQUIRE(waited == pid);

  if (WIFEXITED(child_status)) {
    int exit_code = WEXITSTATUS(child_status);
    switch (exit_code) {
    case 0:
      return;
    case 1:
      FAIL("sigprot_handler caught wrong signal or si code (expected "
           "signal=SIGPROT si_code=%d)",
           expected_code);
      break;
    case 2:
      FAIL("sigaction(SIGPROT) call failed in child process");
      break;
    case 3:
      FAIL("child trigger didn't trap the signal (signal=SIGPROT si_code=%d)",
           expected_code);
      break;
    default:
      FAIL("child exited with unexpected exit code %d", exit_code);
      break;
    }
  } else if (WIFSIGNALED(child_status)) {
    FAIL("child died from signal %d instead of handling SIGPROT",
         WTERMSIG(child_status));
  } else {
    FAIL("child ended with unexpected wait status 0x%x",
         (unsigned)child_status);
  }
}

typedef struct {
  fir_t *filter;
  const float *input;
  float *output;
  size_t n_samples;
} fir_block;

static void process_block(void *context) {
  fir_block *block = (fir_block *)context;
  fir_process_block(block->filter, block->input, block->output,
                    block->n_samples);
}

static void test_output_buffer_too_small(void) {
  const float kernel[1] = {1.0f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  const size_t n_samples = sizeof(input) / sizeof(input[0]);
  float output[2] = {0.0f, 0.0f}; // too small output buffer (n_samples is 4,
                                  // while output capacity is 2)

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_block block = {.filter = filter,
                     .input = input,
                     .output = output,
                     .n_samples = n_samples};
  expect_sigprot(PROT_CHERI_BOUNDS, process_block, &block);

  fir_delete(filter);
}

static void test_input_buffer_too_small(void) {
  const float kernel[1] = {1.0f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[2] = {1.0f, 2.0f};
  const size_t n_samples = 4; // n_samples is 4 while input has 2 elements
  float output[4] = {0.0f, 0.0f, 0.0f, 0.0f};

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_block block = {.filter = filter,
                     .input = input,
                     .output = output,
                     .n_samples = n_samples};
  expect_sigprot(PROT_CHERI_BOUNDS, process_block, &block);

  fir_delete(filter);
}

static void process_block_tag_cleared(void *context) {
  fir_block *block = (fir_block *)context;
  block->output = cheri_tag_clear(block->output);
  fir_process_block(block->filter, block->input, block->output,
                    block->n_samples);
}

static void test_output_pointer_tag_cleared(void) {
  const float kernel[1] = {1.0f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  const size_t n_samples = sizeof(input) / sizeof(input[0]);
  float output[4] = {0.0f, 0.0f, 0.0f, 0.0f};

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_block block = {.filter = filter,
                     .input = input,
                     .output = output,
                     .n_samples = n_samples};
  expect_sigprot(PROT_CHERI_TAG, process_block_tag_cleared, &block);

  fir_delete(filter);
}

static void process_block_store_permission_removed(void *context) {
  fir_block *block = (fir_block *)context;
  float *ro_output = cheri_perms_clear(block->output, CHERI_PERM_STORE);
  fir_process_block(block->filter, block->input, ro_output, block->n_samples);
}

static void test_output_pointer_store_permission_removed(void) {
  const float kernel[1] = {1.0f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  const size_t n_samples = sizeof(input) / sizeof(input[0]);
  float output[4] = {0.0f, 0.0f, 0.0f, 0.0f};

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_block block = {.filter = filter,
                     .input = input,
                     .output = output,
                     .n_samples = n_samples};
  expect_sigprot(PROT_CHERI_PERM, process_block_store_permission_removed,
                 &block);

  fir_delete(filter);
}

static void process_block_load_permission_removed(void *context) {
  fir_block *block = (fir_block *)context;
  const float *unreadable_input =
      cheri_perms_clear(block->input, CHERI_PERM_LOAD);
  fir_process_block(block->filter, unreadable_input, block->output,
                    block->n_samples);
}

static void test_input_pointer_load_permission_removed(void) {
  const float kernel[1] = {1.0f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  const size_t n_samples = sizeof(input) / sizeof(input[0]);
  float output[4] = {0.0f, 0.0f, 0.0f, 0.0f};

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_block block = {.filter = filter,
                     .input = input,
                     .output = output,
                     .n_samples = n_samples};
  expect_sigprot(PROT_CHERI_PERM, process_block_load_permission_removed,
                 &block);

  fir_delete(filter);
}
#endif

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);

#ifdef __CHERI_PURE_CAPABILITY__
  RUN_TEST(test_output_buffer_too_small);
  RUN_TEST(test_input_buffer_too_small);
  RUN_TEST(test_output_pointer_tag_cleared);
  RUN_TEST(test_output_pointer_store_permission_removed);
  RUN_TEST(test_input_pointer_load_permission_removed);
#else
  skip_test("test_output_buffer_too_small",
            "requires purecap capability bounds not present in hybrid or plain "
            "modes");
  skip_test("test_input_buffer_too_small",
            "requires purecap capability bounds not present in hybrid or plain "
            "modes");
  skip_test("test_output_pointer_tag_cleared",
            "requires capability tag operations not present in hybrid or plain "
            "modes");
  skip_test("test_output_pointer_store_permission_removed",
            "requires capability permission operations not present in hybrid "
            "or plain modes");
  skip_test("test_input_pointer_load_permission_removed",
            "requires capability permission operations not present in hybrid "
            "or plain modes");
#endif
  return test_summary();
}

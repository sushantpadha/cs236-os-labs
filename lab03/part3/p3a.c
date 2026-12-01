#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char * const argv[]) {
  int fd_in, fd_out;

  // 1. Check for correct number of command-line arguments
  if(argc != 3) {
    printf("Usage: %s <input_file> <output_file>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  printf("argv[1]: %s, argv[2]: %s\n", argv[1],argv[2]);
  

  // 2. Open input file for reading
  int ifile = open(argv[1], O_RDONLY);

  // 3. Open output file for writing (create/truncate as needed)
  int ofile = open(argv[2], O_CREAT|O_TRUNC|O_WRONLY, S_IRWXU);

  // 4. Redirect STDIN to input file using dup2()  
  dup2(ifile, 0);
  // 5. Redirect STDOUT to output file using dup2()
  dup2(ofile, 1);

  // 6. Close unused file descriptors
  close(ifile); close(ofile);

  // 7. Execute the inbuilt cat command using exec()
  execvp("cat", (char * const[]){(char * const)"cat", 0});

  return 0;
}

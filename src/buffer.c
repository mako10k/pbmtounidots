#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

void
print_usage (FILE * fp, int argc, char *const argv[])
{
  fprintf (fp,
	   "Usage:\n"
	   "  %s [options]\n"
	   "\n"
	   "Options:\n"
	   "  -d dir   : buffer directory\n"
	   "  -s size  : maximum buffer file size\n"
	   "  -m size  : minimum buffer file size\n"
	   "  -h       : print this usage\n" "\n", argv[0]);
}

void *
buffer_new (int fd, off_t size)
{
  void *buf;
  if (ftruncate (fd, size) == -1)
    {
      perror ("ftruncate");
      exit (EXIT_FAILURE);
    }
  if ((buf =
       mmap (NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd,
	     0)) == MAP_FAILED)
    {
      perror ("mmap");
      exit (EXIT_FAILURE);
    }
  return buf;
}

void *
buffer_resize (int fd, void *buf, off_t old_size, off_t new_size)
{
  if ((buf = mremap (buf, old_size, new_size, MREMAP_MAYMOVE)) == MAP_FAILED)
    {
      perror ("mremap");
      exit (EXIT_FAILURE);
    }
  if (ftruncate (fd, new_size) == -1)
    {
      perror ("ftruncate");
      exit (EXIT_FAILURE);
    }
  return buf;
}

int
main (int argc, char *const argv[])
{
  int fd;
  char *buf;
  off_t bufsiz = 0;
  off_t bufbgn = 0;
  off_t bufend = 0;
#define buflen (bufend - bufbgn)
#define bufcap (bufsiz - bufend)
  int stdin_eof = 0;

  char const *opt_tmpdir = "/tmp";
  int opt_minbufsiz = 8192;
  long long int opt_maxbufsiz = LLONG_MAX;

  int opt;
  char *p;

  while ((opt = getopt (argc, argv, "d:s:m:h")) != -1)
    {
      switch (opt)
	{
	case 'd':
	  opt_tmpdir = optarg;
	  break;
	case 's':
	  opt_maxbufsiz = strtoll (optarg, &p, 0);
	check_numeric_optarg:
	  if (optarg == p || *p != '\0')
	    {
	      fprintf (stderr, "%s is invalid argument for -%c\n", optarg,
		       opt);
	      print_usage (stderr, argc, argv);
	      exit (EXIT_FAILURE);
	    }
	  break;
	case 'm':
	  opt_minbufsiz = strtoll (optarg, &p, 0);
	  goto check_numeric_optarg;
	case 'h':
	  print_usage (stdout, argc, argv);
	  exit (EXIT_FAILURE);
	default:
	  exit (EXIT_FAILURE);
	}
    }
  if (strlen (opt_tmpdir) > PATH_MAX)
    {
      fprintf (stderr, "temporary directory path is too long\n");
      exit (EXIT_FAILURE);
    }

  if ((fd = open (opt_tmpdir, O_TMPFILE | O_RDWR, 0600)) == -1)
    {
      if (errno == EISDIR || errno == ENOENT)
	{
	  char template[PATH_MAX];

	  if (snprintf (template, PATH_MAX, "%s/bufferXXXXXX", opt_tmpdir) >
	      PATH_MAX)
	    {
	      fprintf (stderr, "template file name is too long\n");
	      exit (EXIT_FAILURE);
	    }
	  if ((fd = mkstemp (template)) == -1)
	    {
	      perror ("mkstemp");
	      exit (EXIT_FAILURE);
	    }
	  if (unlink (template) == -1)
	    {
	      perror ("unlink");
	      exit (EXIT_FAILURE);
	    }
	}
      else
	{
	  perror ("open");
	  exit (EXIT_FAILURE);
	}
    }

  bufsiz = opt_minbufsiz;
  buf = buffer_new (fd, bufsiz);

  for (;;)
    {
      fd_set rfds, wfds;
      int nfds;

      FD_ZERO (&rfds);
      FD_ZERO (&wfds);
      nfds = -1;

      if (!stdin_eof && buflen < opt_maxbufsiz)
	{
	  FD_SET (STDIN_FILENO, &rfds);
	  if (nfds < STDIN_FILENO)
	    {
	      nfds = STDIN_FILENO;
	    }
	}
      if (buflen > 0)
	{
	  FD_SET (STDOUT_FILENO, &wfds);
	  if (nfds < STDOUT_FILENO)
	    {
	      nfds = STDOUT_FILENO;
	    }
	}
      if (nfds == -1)
	{
	  exit (EXIT_SUCCESS);
	}

      if (select (nfds + 1, &rfds, &wfds, NULL, NULL) == -1)
	{
	  perror ("select");
	  exit (EXIT_FAILURE);
	}
      if (FD_ISSET (STDOUT_FILENO, &wfds))
	{
	  ssize_t wsize;
	  if ((wsize = write (STDOUT_FILENO, buf + bufbgn, buflen)) == -1)
	    {
	      perror ("write");
	      exit (EXIT_FAILURE);
	    }
	  bufbgn += wsize;

	  if (bufsiz >= opt_minbufsiz * 2 && bufbgn > bufsiz / 2)
	    {
	      off_t bufsiz_new = bufsiz / 2;
	      memmove (buf + bufbgn - bufsiz_new, buf + bufbgn, buflen);
	      buf = buffer_resize (fd, buf, bufsiz, bufsiz_new);
	      bufbgn -= bufsiz_new;
	      bufend -= bufsiz_new;
	      bufsiz = bufsiz_new;
	    }

	}
      if (FD_ISSET (STDIN_FILENO, &rfds))
	{
	  ssize_t rsize;
	  if (bufcap < opt_minbufsiz)
	    {
	      if (bufcap + bufbgn < opt_minbufsiz && bufsiz < opt_maxbufsiz)
		{
		  off_t bufsiz_new = bufsiz * 2;
		  if (bufsiz_new > opt_maxbufsiz)
		    {
		      bufsiz_new = opt_maxbufsiz;
		    }
		  buf = buffer_resize (fd, buf, bufsiz, bufsiz_new);
		  bufsiz = bufsiz_new;
		}
	      else
		{
		  if (buflen > 0)
		    {
		      memmove (buf, buf + bufbgn, buflen);
		    }
		  bufend = buflen;
		  bufbgn = 0;
		}
	    }
	  switch (rsize = read (STDIN_FILENO, buf + bufend, bufcap))
	    {
	    case -1:
	      perror ("read");
	      exit (EXIT_FAILURE);
	    case 0:
	      stdin_eof = 1;
	      break;
	    default:
	      bufend += rsize;
	    }
	}
      if (stdin_eof && bufbgn == bufend)
	{
	  exit (EXIT_SUCCESS);
	}
    }
}

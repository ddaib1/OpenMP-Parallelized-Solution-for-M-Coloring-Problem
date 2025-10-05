/*
 Title: M-Coloring Problem
 Name: Daibik DasGupta
 RowanID: 916479074
 Assignment #: Final Project
 To Compile: gcc -o ouput -fopenmp mcoloring_parallel.c
 To Run: ./output <vertices> <num_colors> <num_threads>
 Flags: -DPRINT_INFO (Prints the adjacency matrix and solution pattern)
*/

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <omp.h>

double getTime(void)
{
	struct timeval tval;
  gettimeofday(&tval, NULL);
  return((double)tval.tv_sec + (double)tval.tv_usec/1000000.0);
}

int **arrayAlloc(int **graph, int vert)
{
	//storing 2D array as an array of pointers
	graph = (int**)malloc(vert*sizeof(int));
	for(int i=0; i<vert; i++)
		graph[i] = (int*)malloc(vert*sizeof(int));
	return graph;
}

void arrayPrint(int **graph, int vert)
{
	//print out the adjacency matrix to denote connected vertices
	for(int i=0; i<vert; i++)
	{
		printf("\n|");
		for(int j=0; j<vert; j++)
		{
			if(graph[i][j] == 0)
				printf("   |");
			else
				printf(" 1 |");
		}
	}
	printf("\n");
}

void generateRandomGraph(int **graph, int vert)
{
	srand(time(NULL)); //seed for random number generation

  //initialize the graph with all edges as false (no edges)
  for(int i=0; i<vert; i++)
    for(int j=0; j<vert; j++)
            graph[i][j] = 0;

  //generating random edges to ensure no unconnected vertices
  for(int i=0; i<vert; i++)
  {
    int connectedVertex = i;
    while (connectedVertex==i) //ensure the vertex is not connected to itself
      connectedVertex = rand() % vert;
		//since the graph is undirected
    graph[i][connectedVertex] = 1;
    graph[connectedVertex][i] = 1;
  }

  //generating additional random edges
  for(int i=0; i<vert; i++)
    for(int j=i+1; j<vert; j++)
      if((graph[i][j] != 1) && (rand()%2 == 1))
      {
        graph[i][j] = 1;
        graph[j][i] = 1;
      }
}

//checks if adjacent vertices have the same color or not
bool isSafe(int **graph, int vert, int *color, int c, int v)
{
	for(int i=0; i<vert; i++)
		if(graph[v][i] && c == color[i])
			return false;

	return true;
}

bool graphColoringUtil(int **graph, int vert, int m, int *color, int v)
{
	if(v == vert)
		return true;
	bool res = false; //used to track whether a valid color is found in a thread

	#pragma omp parallel for shared (res)
	for(int c=1; c<=m; c++)
	{
		//ensuring that it is safe to apply color c to vertex v
		if(!res && isSafe(graph, vert, color, c, v))
		{
			color[v] = c;
			//recurring function to apply color to the other vertices
			res = graphColoringUtil(graph, vert, m, color, v+1);
			if(!res)
			{
				#pragma omp atomic write
				color[v] = 0; //remove color c if a solution cannot be created
			}
		}
	}

	//if no color can be assigned to this vertex then return false
	return res;
}

void printPattern(int *color, int vert)
{
	//output pattern of colors in the solution
	printf("Following are the assigned colors ->");
	for(int i=0; i<vert; i++)
		printf(" %d ", color[i]);
	printf("\n");
}

bool graphColoring(int **graph, int vert, int m)
{
	//initialize all color values as 0
	int *color = (int*)malloc(vert*sizeof(int));
	for(int i=0; i<vert; i++)
		color[i] = 0;

	//call graphColoringUtil() for vertex 0
	if(graphColoringUtil(graph, vert, m, color, 0) == false)
	{
		printf("Solution does not exist.");
		return false;
	}

	//print the solution
	printf("Solution exists. ");
	#ifdef PRINT_INFO
	printPattern(color, vert);
	#endif
	return true;
}

//driver function
int main(int argc, char *argv[])
{
	if(argc != 4)
	{
  	printf("Usage: %s <vertices> <num_colors> <num_threads>\n", argv[0]);
  	return 1;
  }

	//initializing all variables from input
	int vert = atoi(argv[1]);
  int num_colors = atoi(argv[2]);
	int nthreads = atoi(argv[3]);
	int **graph = NULL;
  double starttime, endtime;

	//producing the adjacency matrix based on vertices
	graph = arrayAlloc(graph, vert);
	generateRandomGraph(graph, vert);
	#ifdef PRINT_INFO
	arrayPrint(graph, vert);
	#endif

	// setting the number of OpenMP threads
	omp_set_num_threads(nthreads);

	//running primary function and checking time taken
	starttime = getTime();
	graphColoring(graph, vert, num_colors);
	endtime = getTime();
	printf("\nExecution time: %lf seconds\n", endtime-starttime);
	free(graph);

	return 0;
}

// Mundo.cpp: implementation of the CMundoServidor class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <signal.h>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundoServidor::CMundoServidor()
{
	Init();
}

CMundoServidor::~CMundoServidor()
{
//Cierre de la tubería FIFO:
close (fd_fifo);
for (int i = 0; i < conexiones.size(); i++)
	conexiones[i].Close();
servidor.Close();
}

void CMundoServidor::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundoServidor::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundoServidor::OnTimer(int value)
{	
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		
		//JUGADOR 2 MARCA UN PUNTO: Envío de mensaje a la tubería FIFO:
		char cad[70];
		sprintf(cad, "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n", puntos2);
		write (fd_fifo, cad, strlen(cad));
		
		//COMPROBACIÓN DE VICTORIA:
		if (puntos2>=3){
		sprintf(cad, "FIN DE LA PARTIDA, GANADOR: Jugador 2\n");
		write(fd_fifo, cad, strlen(cad));
		close(fd_fifo);
		exit(0); //Cierre del programa de tenis completo.
		}
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		
		//JUGADOR 1 MARCA UN PUNTO: Envío de mensaje a la tubería FIFO:
		char cad[70];
		sprintf(cad, "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n", puntos1);
		write (fd_fifo, cad, strlen(cad));
		
		//COMPROBACIÓN DE VICTORIA:
		if (puntos1>=3){
		sprintf(cad, "FIN DE LA PARTIDA, GANADOR: Jugador 1\n");
		write(fd_fifo, cad, strlen(cad));
		close(fd_fifo);
		exit(0); //Cierre del programa de tenis completo.
		}
	}

	//envío de coordenadas al cliente:
	char cad[200];
	sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
        esfera.centro.x, esfera.centro.y,
        jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
        jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
        puntos1, puntos2);
	for (int i=0;i<conexiones.size();i++)
	conexiones[i].Send(cad, sizeof(cad));

}

struct ParamHilo
{
	CMundoServidor* mundo;
	int indice;
};

void* hilo_comandos(void* d)
{
	ParamHilo* p=(ParamHilo*) d;
	p->mundo->RecibeComandosJugador(p->indice);
	delete p;
	return NULL;
}

void* hilo_conexiones(void* d)
{
	CMundoServidor* p = (CMundoServidor*) d;
	p->GestionaConexiones();
	return NULL;
}

void CMundoServidor::GestionaConexiones()
{
	while(1){
		Socket s=servidor.Accept();

		char nombre[100];
		s.Receive(nombre, sizeof(nombre));

		conexiones.push_back(s);
		nombres.push_back(nombre);
		int indice=conexiones.size()-1;

		if (indice==0) printf("Cliente%d conectado: %s (controla la raqueta 1)\n", indice, nombre);
		if (indice==1) printf("Cliente%d conectado: %s (controla la raqueta 2)\n", indice, nombre);
		else printf("Cliente%d conectado: %s (espectador)\n", indice, nombre);

		ParamHilo* param=new ParamHilo;
		param->mundo=this;
		param->indice=indice;
		pthread_t th;
		pthread_create(&th, NULL, hilo_comandos, param);
		pthread_detach(th);
	}
}

void CMundoServidor::RecibeComandosJugador(int indice)
{
	while(1){
		usleep(10);
		char cad[100];
		int n=conexiones[indice].Receive(cad, sizeof(cad));
		if(n<=0){
			printf("Cliente %d (%s) desconectado\n", indice, nombres[indice].c_str());
			return;
		}
		unsigned char key;
		sscanf(cad, "%c", &key);

		if (indice==0){
			if (key == 'w')jugador1.velocidad.y=4;
			if (key == 's')jugador1.velocidad.y=-4;
		}

		else if (indice==1){
			if (key == 'o')jugador2.velocidad.y=4;
			if (key == 'l')jugador2.velocidad.y=-4;
		}
	}

}

void CMundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

void CMundoServidor::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
//inicialización de la tubería FIFO
fd_fifo=open("fifo", O_WRONLY);
if (fd_fifo<0){
  perror("No puede abrirse el FIFO en el TENIS (el que escribe)");
  }

	signal (SIGPIPE, SIG_IGN);

	char ip[]= "127.0.0.1";
	int puerto = 12000;
	conexiones.reserve(20);
	servidor.InitServer(ip,puerto);

	pthread_create(&this_conexiones, NULL, hilo_conexiones, this);
}

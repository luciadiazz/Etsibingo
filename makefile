bingo: locutor carton jugador elimina
	gcc -Wall -W bingo.c -o bingo
locutor: carton jugador elimina
	gcc -Wall -W locutor.c fisher_yates.c -o locutor
carton: jugador elimina
	gcc -Wall -W carton.c fisher_yates.c -o carton
jugador: elimina
	gcc -Wall -W jugador.c -o jugador
elimina:
	gcc -Wall -W eliminaMC.c -o elimina
borrar:
	rm -r bingo locutor carton jugador elimina

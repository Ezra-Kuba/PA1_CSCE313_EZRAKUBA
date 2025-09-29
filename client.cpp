/*
	Original author of the starter code
    Tanzir Ahmed
    Department of Computer Science & Engineering
    Texas A&M University
    Date: 2/8/20
	
	Please include your Name, UIN, and the date below
	Name: Ezra Kuba
	UIN: 533005459
	Date: 9/16/2025
*/
#include "common.h"
#include "FIFORequestChannel.h"

using namespace std;


int main (int argc, char *argv[]) {
	int opt;
	int p = 1;
	double t = 0.0;
	int e = 1;
	int m = MAX_MESSAGE;
	bool new_chan = false;
	
	string filename = "";
	while ((opt = getopt(argc, argv, "p:t:e:f:m:c")) != -1) {
		switch (opt) {
			case 'p':
				p = atoi (optarg);
				break;
			case 't':
				t = atof (optarg);
				break;
			case 'e':
				e = atoi (optarg);
				break;
			case 'f':
				filename = optarg;
				break;
			case 'm':
				m = atoi(optarg);
				break;
			case 'c':
				new_chan = true;
				break;
		}
	}

	//fork, then execvp to start the server
	
	pid_t pid = fork();
	if(pid<0){/
		perror("fork failed");
		exit(1);
	}
	if(pid==0){
		char path[] = "./server";
		string m_val = to_string(m);
		char* args[] = {path, (char*)"-m", (char*)m_val.c_str(), NULL};
		if(execvp(args[0], args) < 0){
			perror("execvp fail!!!");
			exit(1);
		}
	}
	


	FIFORequestChannel chan("control", FIFORequestChannel::CLIENT_SIDE);

	//make default channel point to control channel
	FIFORequestChannel* defChan = &chan; 
	//if new channel, create new channel, assign defchan to new chan
	
	if (new_chan) {
		MESSAGE_TYPE nc = NEWCHANNEL_MSG;
		chan.cwrite(&nc, sizeof(MESSAGE_TYPE));

		char new_name[100];
		chan.cread(new_name, sizeof(new_name));

		defChan = new FIFORequestChannel(new_name, FIFORequestChannel::CLIENT_SIDE);
		cout << "New channel created: " << new_name << endl;
	}

	system("mkdir -p received");

	//single data point for when p, t, e != -1
	// example data point request
    //max message size is 256
	if(t != 0.0 && filename == ""){
		datamsg x(p, t, e); //patient, time, ecg

		
		
		defChan->cwrite(&x, sizeof(datamsg)); // question
		double reply;
		defChan->cread(&reply, sizeof(double)); //answer
		cout << "For person " << p << ", at time " << t << ", the value of ecg " << e << " is " << reply << endl;
	}

	ofstream outfile("received/x1.csv");
	if(!outfile.is_open()){
		cerr << "could not open file";
		exit(1);
	}

	//if p >0, t = 0.0, and no filename, get 1000 data points for ecg1 and ecg2
	if(p>0 && t == 0.0 && filename == ""){
		double t_curr =0.0;
		for(int i = 0; i < 1000; i++){
			//get ecg1 values
			datamsg d1(p, t_curr, 1);
			defChan->cwrite(&d1, sizeof(datamsg));
			double val1;
			defChan->cread(&val1, sizeof(double));

			//get ecg2 values
			datamsg d2(p, t_curr, 2);
			defChan->cwrite(&d2, sizeof(datamsg));
			double val2;
			defChan->cread(&val2, sizeof(double));

			outfile << t_curr << "," << val1 << "," << val2 << endl; //write to file
			t_curr += 0.004; //increments time by 4ms
		}
		outfile.close(); //close file
	}



    \
	
	
	if (filename != ""){
		filemsg fm(0,0);
		string fname = filename;
		int len = sizeof(filemsg) + (filename.size() + 1);
		char* buf2 = new char[len];
		memcpy(buf2, &fm, sizeof(filemsg));
		strcpy(buf2 + sizeof(filemsg), filename.c_str());


		defChan->cwrite(buf2, len);  // I want the file length;

		int64_t filesize = 0; 
		defChan->cread(&filesize, sizeof(int64_t));

		char* buf3 = new char[m];//create buffcapcaity m

		std::ofstream outfile;
		outfile.open("received/" + filename, std::ios::binary);
		


		

		
		//loop to get file in chunks of m, unless less than m, then do remainder
		int64_t offset = 0;
		int64_t remainder = filesize;
		std::cout << " Getting here";

		while(remainder > 0){
			int chunk = min((int64_t)m, remainder);
			filemsg* filemsg2 = (filemsg*)buf2;
			filemsg2->offset = offset;
			filemsg2->length = chunk;

			cout << filemsg2->offset << " " << filemsg2->length << " " << remainder << endl;
			defChan->cwrite(buf2, len);
			defChan->cread(buf3, chunk);
			outfile.write(buf3, chunk);

			offset += chunk;
			remainder -= chunk;
		}

		delete[] buf2;
		delete[] buf3;
		outfile.close();
		

	}


	// closing the channel    
    MESSAGE_TYPE quit = QUIT_MSG;
    defChan->cwrite(&quit, sizeof(MESSAGE_TYPE));

	if(new_chan){
		delete defChan;
		chan.cwrite(&quit, sizeof(MESSAGE_TYPE));
	}
}
#include <array>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
struct Word {
    uint64_t first=0,second=0;
    Word operator^(Word other)const{return {first^other.first,second^other.second};}
    int weight()const{return __builtin_popcountll(first|second);}
};
struct Search {
    Word rows[128],terms[352];
    vector<int> incident[128];
    int count=0;
    void add(int left,int right){
        terms[count]=rows[left]^rows[right];
        incident[left].push_back(count);
        incident[right].push_back(count++);
    }
    Search(const string &path){
        ifstream input(path);
        if(!input){cerr<<"Cannot open "<<path<<'\n';exit(1);}
        string line,axes="IXZY";
        for(int index=0;index<128;index++){
            if(!(input>>line) || line.size()!=64){cerr<<"Invalid line "<<index<<'\n';exit(1);}
            for(int col=0;col<64;col++){
                auto pos=axes.find(line[col]);
                if(pos==string::npos){cerr<<"Invalid Pauli char\n";exit(1);}
                uint64_t value=static_cast<uint64_t>(pos);
                rows[index].first|=(value&1)<<col;
                rows[index].second|=(value>>1)<<col;
            }
        }
        for(int index=0;index<128;index++){
            add(index,index^1);
            if(index>=16) add(index,(index-16)^1);
            if(index%16>=2) add(index,(index-2)^1);
        }
    }
    void run(string path){
        int best=0,ties=0;
        array<int,4> selected{},result{};
        bool touched[352]{};
        auto visit=[&](auto &self,int depth,int start,Word pulse)->void{
            if(depth<4){
                for(int index=start;index<128;index++){
                    selected[depth]=index;
                    for(int term:incident[index]) touched[term]^=1;
                    self(self,depth+1,index+1,pulse^rows[index]);
                    for(int term:incident[index]) touched[term]^=1;
                }
                return;
            }
            int delta=0;
            for(int index:selected) for(int term:incident[index]) if(touched[term])
                delta+=(pulse^terms[term]).weight()-terms[term].weight();
            if(delta<best){best=delta;ties=0;}
            if(delta==best){ties++;result=selected;}
        };
        visit(visit,0,0,{});
        cerr<<path<<" delta "<<best<<" ties "<<ties<<endl;
        if(best<0){
            Word pulse;
            for(int index:result) pulse=pulse^rows[index];
            for(int index:result) rows[index]=rows[index]^pulse;
            ofstream out(path+".pulse");
            for(auto row:rows){
                for(int col=0;col<64;col++) out<<"IXZY"[((row.first>>col)&1)+2*((row.second>>col)&1)];
                out<<'\n';
            }
        }
    }
};
int main(int argc,char **argv){
    if(argc!=2){cerr<<"Usage: nonlocal <block_file>\n";return 2;}
    Search search(argv[1]);
    search.run(argv[1]);
    return 0;
}

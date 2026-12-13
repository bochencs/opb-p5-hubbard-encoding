#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>
using namespace std;

int sym(int left,int right){
    return __builtin_parity((((left>>1)&right)^((right>>1)&left))&0x55555555);
}
struct Plane {int first,second;};
using Triple=array<int,3>;
template<int width> struct Exact {
    static constexpr int limit=1<<(2*width), total=limit*(limit-1)/12;
    struct Entry { int first,second,dual1,dual2; };
    vector<Entry> planes;
    Exact(){
        auto dual=[](int mask){return ((mask&0x55555555)<<1)|((mask>>1)&0x55555555);};
        for(int first=1;first<limit;first++) for(int second=first+1;second<limit;second++)
            if(second<(first^second)&&sym(first,second)) planes.push_back({first,second,dual(first),dual(second)});
        assert(planes.size()==total);
    }
    int price[total],best;
    array<int,width> result,current;
    int lists[width][total];
    void search(int depth,int size,int partial){
        for(int pos=0;pos<size;pos++){
            int idx=lists[depth][pos];
            if(partial+(width-depth)*price[idx]>=best) break;
            current[depth]=idx;
            if(depth==width-1){best=partial+price[idx];result=current;return;}
            auto plane=planes[idx];
            int next=0;
            for(int other=pos+1;other<size;other++){
                int candidate=lists[depth][other];
                if(partial+price[idx]+(width-1-depth)*price[candidate]>=best) break;
                auto test=planes[candidate];
                if(!(__builtin_parity(plane.dual1&test.first)|__builtin_parity(plane.dual2&test.first)|
                    __builtin_parity(plane.dual1&test.second)|__builtin_parity(plane.dual2&test.second)))
                    lists[depth+1][next++]=candidate;
            }
            if(next>=width-1-depth) search(depth+1,next,partial+price[idx]);
        }
    }
    bool solve(int *weights,int old){
        best=old;
        int size=0;
        for(int idx=0;idx<total;idx++){
            auto plane=planes[idx];
            price[idx]=weights[plane.first]+weights[plane.second]+weights[plane.first^plane.second];
            if(price[idx]<old) lists[0][size++]=idx;
        }
        int minimum=*min_element(price,price+total);
        size=remove_if(lists[0],lists[0]+size,[&](int idx){return price[idx]+(width-1)*minimum>=old;})-lists[0];
        sort(lists[0],lists[0]+size,[&](int left,int right){return price[left]<price[right];});
        search(0,size,0);
        return best<old;
    }
};
template<int count> struct Catalog {
    vector<Plane> planes;
    vector<Triple> choices;
    void extend(Triple indices,int depth,int start){
        if(depth==count){choices.push_back(indices);return;}
        for(int index=start;index<int(planes.size());index++){
            auto [first,second]=planes[index];
            bool valid=true;
            for(int pos=0;pos<depth;pos++){
                auto [left,right]=planes[indices[pos]];
                if(sym(left,first)||sym(left,second)||sym(right,first)||sym(right,second)) valid=false;
            }
            if(valid){indices[depth]=index;extend(indices,depth+1,index+1);}
        }
    }
    Catalog(){
        for(int first=1;first<(1<<(2*count));first++)
            for(int second=first+1;second<(1<<(2*count));second++)
                if(second<(first^second)&&sym(first,second)) planes.push_back({first,second});
        extend({},0,0);
        assert(choices.size()==(count==2?10:1120));
    }
};

template<int side,int spins> struct State {
    static constexpr int sites=side*side, qubits=spins*sites;
    static constexpr int terms=4*side*(side-1)*spins+(spins+1)*sites;
    using Bits=bitset<terms>;
    using Rows=bitset<2*qubits>;
    array<Bits,2*qubits> table;
    array<Rows,2*qubits> rows;
    int cost=0;
    State(string file){
        ifstream input(file);
        string row,axes="IXZY";
        vector<int> parity(sites);
        for(int index=0;index<2*sites;index++){
            input>>row;
            assert(input && row.size()==sites && row.find_first_not_of(axes)==string::npos);
            for(int col=0;col<sites;col++){
                int value=axes.find(row[col]);
                parity[col]^=value;
                for(int spin=0;spin<spins;spin++) for(int bit=0;bit<2;bit++)
                    rows[2*(col+spin*sites)+bit][index+spin*2*sites]=(value>>bit)&1;
            }
        }
        if(spins==2) for(int col=0;col<2*sites;col++) for(int index=2*sites;index<4*sites;index++)
            rows[col][index]=(parity[col/2]>>(col%2))&1;
        for(int col=0;col<2*qubits;col++){
            auto &image=rows[col];
            int term=0;
            for(int site=0;site<sites;site++){
                bool both=false;
                for(int spin=0;spin<spins;spin++){
                    int base=2*(site+spin*sites);
                    for(int axis:{0,1}){
                        if(site%side) table[col][term++]=image[base+axis]^image[base-1-axis];
                        if(site>=side) table[col][term++]=image[base+axis]^image[base-2*side+1-axis];
                    }
                    bool onsite=image[base]^image[base+1];
                    table[col][term++]=onsite;
                    both^=onsite;
                }
                table[col][term++]=both;
            }
            assert(term==terms);
            if(col%2) cost+=(table[col]|table[col-1]).count();
        }
    }
    void save(string file){
        ofstream out(file);
        for(int site=0;site<sites;site++) for(int spin=0;spin<spins;spin++) for(int axis:{0,1}){
            int index=2*(site+spin*sites)+axis;
            for(int col=0;col<2*qubits;col+=2) out<<"IXZY"[rows[col][index]+2*rows[col+1][index]];
            out<<'\n';
        }
    }
    template<int count> bool optimize(Triple group,mt19937 &rng,int slack){
        static const Catalog<count> catalog;
        constexpr int limit=1<<(2*count);
        int cols[2*count];
        Bits sums[limit];
        int weights[limit],price[336],old=0;
        for(int bit=0;bit<2*count;bit++){
            cols[bit]=2*group[bit/2]+bit%2;
            int power=1<<bit;
            for(int lower=0;lower<power;lower++){
                sums[power+lower]=sums[lower]^table[cols[bit]];
                weights[power+lower]=sums[power+lower].count();
            }
            if(bit%2) old+=weights[power]+weights[power/2]+weights[power+power/2];
        }
        int index=0;
        for(auto [first,second]:catalog.planes) price[index++]=weights[first]+weights[second]+weights[first^second];
        int best=old+2*max(slack,0), ties=0;
        Triple chosen{};
        if(slack>=0){
            chosen=catalog.choices[rng()%catalog.choices.size()];
            int value=price[chosen[0]]+price[chosen[1]]+(count==3?price[chosen[2]]:0);
            if(value>best) return false;
            best=value;
            ties=2;
        } else {
            for(auto choice:catalog.choices){
                int value=price[choice[0]]+price[choice[1]]+(count==3?price[choice[2]]:0);
                if(value>best) continue;
                if(value<best){best=value;ties=0;}
                if(rng()%++ties==0) chosen=choice;
            }
        }
        if(!ties || (best==old && ties==1)) return false;
        Rows update[2*count];
        for(int bit=0;bit<2*count;bit++){
            Plane plane=catalog.planes[chosen[bit/2]];
            int mask=bit%2?plane.second:plane.first;
            table[cols[bit]]=sums[mask];
            for(;mask;mask&=mask-1) update[bit]^=rows[cols[__builtin_ctz(mask)]];
        }
        for(int bit=0;bit<2*count;bit++) rows[cols[bit]]=update[bit];
        cost+=(best-old)/2;
        return true;
    }
    template<int width> bool exact(array<int,width> group){
        static Exact<width> solver;
        int cols[2*width],weights[solver.limit],old=0;
        Bits sums[solver.limit];
        for(int bit=0;bit<2*width;bit++){
            cols[bit]=2*group[bit/2]+bit%2;
            int power=1<<bit;
            for(int lower=0;lower<power;lower++){
                sums[power+lower]=sums[lower]^table[cols[bit]];
                weights[power+lower]=sums[power+lower].count();
            }
            if(bit%2) old+=weights[power]+weights[power/2]+weights[power+power/2];
        }
        if(!solver.solve(weights,old)) return false;
        Rows update[2*width];
        for(int bit=0;bit<2*width;bit++){
            auto plane=solver.planes[solver.result[bit/2]];
            int mask=bit%2?plane.second:plane.first;
            table[cols[bit]]=sums[mask];
            for(;mask;mask&=mask-1) update[bit]^=rows[cols[__builtin_ctz(mask)]];
        }
        for(int bit=0;bit<2*width;bit++) rows[cols[bit]]=update[bit];
        cost+=(solver.best-old)/2;
        return true;
    }
    void run(string file,int rounds,int seed){
        mt19937 rng(seed);
        State best=*this;
        cerr<<"initial "<<cost<<endl;
        save(file);
        if constexpr(side==8 && spins==1){
            if(getenv("SIX")){
                array<int,6> group;
                while(cin>>group[0]>>group[1]>>group[2]>>group[3]>>group[4]>>group[5]){
                    sort(group.begin(), group.end());
                    if(group.front()<0 || group.back()>=qubits || adjacent_find(group.begin(),group.end())!=group.end()) abort();
                    if(exact<6>(group)){
                        best=*this;
                        save(file);
                        cerr<<"six "<<cost<<endl;
                    }
                }
            }
        }
        for(int step=0;step<rounds;step++){
            if(getenv("ANNEAL")){
                *this=best;
                double heat=0.65+0.1*(rng()%13);
                int root=rng()%qubits;
                auto region=table[2*root]|table[2*root+1];
                vector<int> active;
                for(int col=0;col<qubits;col++) if(step%5==0 || ((table[2*col]|table[2*col+1])&region).any()) active.push_back(col);
                for(int stage=0;stage<24;stage++){
                    vector<Triple> local;
                    for(int first:active) for(int second:active) if(first<second &&
                        ((table[2*first]|table[2*first+1])&(table[2*second]|table[2*second+1])).count()>=2)
                        local.push_back({first,second,0});
                    if(local.empty()) break;
                    double temp=heat*(24-stage)/24.;
                    for(int iter=0;iter<int(local.size())*15;iter++){
                        auto group=local[rng()%local.size()];
                        int slack=int(-temp*log((rng()+1.)/4294967296.));
                        optimize<2>(group,rng,slack);
                    }
                }
            }
            vector<Triple> pairs,triples;
            array<Bits,qubits> support;
            for(int col=0;col<qubits;col++) support[col]=table[2*col]|table[2*col+1];
            for(int first=0;first<qubits;first++){
                vector<int> neighbors;
                for(int second=0;second<qubits;second++) if(first!=second){
                    int overlap=(support[first]&support[second]).count();
                    if(second>first && (step==0 || overlap>=2)) pairs.push_back({first,second,0});
                    if(overlap>=2) neighbors.push_back(second);
                }
                for(int left:neighbors) for(int right:neighbors) if(left<right){
                    if(first>left && (support[left]&support[right]).count()>=2) continue;
                    triples.push_back({first,left,right});
                }
            }
            for(auto *groups:{&pairs,&triples}) for(size_t remaining=groups->size();remaining>1;remaining--)
                swap((*groups)[remaining-1],(*groups)[rng()%remaining]);
            if(getenv("FOUR")){
                vector<array<int,4>> groups;
                for(auto group:triples) for(int col=0;col<qubits;col++){
                    if(find(group.begin(),group.end(),col)!=group.end()) continue;
                    int overlap=0;
                    for(int idx:group) overlap+=(support[idx]&support[col]).count();
                    if(overlap<4) continue;
                    array<int,4> item{group[0],group[1],group[2],col};
                    sort(item.begin(),item.end());
                    groups.push_back(item);
                }
                sort(groups.begin(),groups.end());
                groups.erase(unique(groups.begin(),groups.end()),groups.end());
                shuffle(groups.begin(),groups.end(),rng);
                cerr<<"groups "<<groups.size()<<endl;
                for(auto item:groups) if(exact<4>(item)) cerr<<"four "<<cost<<endl;
            }
            if(getenv("FIVE")){
                vector<pair<int,array<int,5>>> groups;
                for(int sample=0;sample<20000;sample++){
                    array<int,5> item{};
                    item[0]=rng()%qubits;
                    int score=0;
                    for(int depth=1;depth<5;depth++){
                        int bestValue=-1;
                        for(int col=0;col<qubits;col++){
                            if(find(item.begin(),item.begin()+depth,col)!=item.begin()+depth) continue;
                            int value=0;
                            for(int pos=0;pos<depth;pos++) value+=int((support[col]&support[item[pos]]).count());
                            int test=value*10+rng()%90;
                            if(test>bestValue){bestValue=test;item[depth]=col;}
                        }
                    }
                    sort(item.begin(),item.end());
                    for(int first:item) for(int second:item) if(first<second) score+=int((support[first]&support[second]).count());
                    groups.emplace_back(-score,item);
                }
                sort(groups.begin(),groups.end());
                groups.erase(unique(groups.begin(),groups.end()),groups.end());
                cerr<<"five groups "<<groups.size()<<endl;
                int checked=0;
                for(auto &entry:groups){
                    if(exact<5>(entry.second)){cerr<<"five "<<cost<<endl;save(file);}
                    if(++checked%500==0) cerr<<checked<<endl;
                }
            }
            for(auto group:pairs) optimize<2>(group,rng,-1);
            for(auto group:triples) optimize<3>(group,rng,-1);
            if(cost<best.cost){best=*this;save(file);cerr<<step<<" best "<<cost<<endl;}
            else if(cost==best.cost) best=*this;
        }
    }
};

int main(int argc,char **argv){
    if(argc!=7 || (atoi(argv[1])!=8 && atoi(argv[1])!=16) || (atoi(argv[2])!=1 && atoi(argv[2])!=2)){
        cerr<<"usage: cliff L spins single_block_input output rounds seed\n";
        return 2;
    }
    auto run=[&](auto state){state.run(argv[4],atoi(argv[5]),atoi(argv[6]));};
    if(atoi(argv[1])==8){
        if(atoi(argv[2])==1) run(State<8,1>(argv[3]));else run(State<8,2>(argv[3]));
    } else {
        if(atoi(argv[2])==1) run(State<16,1>(argv[3]));else run(State<16,2>(argv[3]));
    }
}

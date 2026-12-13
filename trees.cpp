#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <thread>
#include <vector>
using namespace std;

template<int side> struct Tree {
    static constexpr int sites=side*side, leaves=2*sites+2, nodes=sites+leaves;
    using Bits=bitset<6*sites-4*side>;
    array<array<int,4>,nodes> adj{};
    array<array<int,4>,nodes> ids{};
    array<int,nodes> degree{};
    array<Bits,nodes> cut{};
    int cost=0;
    void link(int first,int second){
        adj[first][degree[first]++]=second;
        adj[second][degree[second]++]=first;
    }
    int slot(int from,int to){
        for(int index=0;index<degree[from];index++) if(adj[from][index]==to) return index;
        abort();
    }
    int build(vector<int> order,int &next){
        if(order.size()==1) return order[0];
        int root=next++;
        int part=(order.size()/3)|1;
        int offset=0;
        for(int count:{part,part,int(order.size())-2*part}){
            link(root,build({order.begin()+offset,order.begin()+offset+count},next));
            offset+=count;
        }
        return root;
    }
    void init(int node,int parent){
        ids[node][slot(node,parent)]=ids[parent][slot(parent,node)]=node;
        if(node>=sites) return;
        for(int child:adj[node]) if(child!=parent){
            init(child,node);
            cut[node]^=cut[child];
        }
        cost+=cut[node].count();
    }
    Tree(int variant){
        int term=0;
        auto add=[&](int left,int right){cut[sites+left].set(term);cut[sites+right].set(term++);};
        vector<int> order;
        for(int site=0;site<sites;site++){
            for(int axis:{0,1}){
                add(2*site,2*site+1);
                if(site%side) add(2*site+axis,2*(site-1)+1-axis);
                if(site>=side) add(2*site+axis,2*(site-side)+1-axis);
            }
            int index=site;
            if(variant%2){if(site/side%2) index^=side-1;}
            else {
                index=0;
                for(int bit=1;bit<side;bit*=2){
                    if(site&(bit*bit)) index+=bit;
                    if(site&(2*bit*bit)) index+=bit*side;
                }
            }
            for(int axis:{0,1}) order.push_back(sites+2*index+axis);
        }
        order.push_back(nodes-2);
        int next=0;
        if(getenv("STAR")){
            array<vector<int>,4> parts;
            for(int site=0;site<sites;site++){
                int quadrant=2*(site/side>=side/2)+(site%side>=side/2);
                for(int axis:{0,1}) parts[quadrant].push_back(sites+2*site+axis);
            }
            int target=variant%2?1:3;
            parts[0].push_back(parts[target][0]);
            parts[target].erase(parts[target].begin());
            parts[2].push_back(nodes-2);
            parts[4-target].push_back(nodes-1);
            next=1;
            for(auto &part:parts) link(0,build(part,next));
        } else link(nodes-1,build(order,next));
        cost=term;
        init(adj[nodes-1][0],nodes-1);
    }
    void save(string path){
        vector<string> rows(2*sites,string(sites,'I'));
        auto visit=[&](auto &self,int node,int parent,string row)->void{
            if(node>=sites){if(node<nodes-2) rows[node-sites]=row;return;}
            int axis=0;
            for(int child:adj[node]) if(child!=parent){
                row[node]="XYZ"[axis++];
                self(self,child,node,row);
            }
        };
        visit(visit,adj[nodes-1][0],nodes-1,string(sites,'I'));
        ofstream out(path);
        for(auto &row:rows) out<<row<<'\n';
    }
    void run(int seed,int cycles){
        bool star=getenv("STAR");
        mt19937 rng(seed);
        Tree best=*this;
        int path[nodes];
        for(int cycle=0;cycle<cycles;cycle++){
            *this=best;
            vector<int> active{int(rng()%sites)};
            int radius=cycle%3==0?sites:3+rng()%6;
            array<int,sites> depth{};
            for(int index=0;index<int(active.size());index++){
                int current=active[index];
                if(depth[current]>=radius) break;
                for(int neighbor:adj[current]) if(neighbor<sites && !depth[neighbor] && neighbor!=active[0]){
                    active.push_back(neighbor);
                    depth[neighbor]=depth[current]+1;
                }
            }
            double start=cycle==0?3.0:cycle%3==0?0.8+0.1*(rng()%7):0.9+0.2*(rng()%10);
            int stepsTotal=cycle==0?260:80;
            for(int step=0;step<stepsTotal;step++){
                double temp=start*pow(0.18/start,double(step)/stepsTotal);
                double accept[128];
                for(int delta=0;delta<128;delta++) accept[delta]=4294967296.*exp(-delta/temp);
                for(int iter=0;iter<int(active.size())*90;iter++){
                    int node=active[rng()%active.size()];
                    int prev=adj[node][rng()%4];
                    int length=0;
                    path[length++]=prev;
                    int steps=1+(rng()%4==0?rng()%9:0);
                    while(true){
                        path[length++]=node;
                        int next=adj[node][rng()%4];
                        if(next==prev) next=adj[node][(find(adj[node].begin(),adj[node].end(),prev)-adj[node].begin()+1+rng()%3)%4];
                        prev=node;
                        node=next;
                        if(node>=sites || length>steps+1) break;
                    }
                    if(length<3) continue;
                    path[length]=node;
                    int inner=path[1],left=path[0],right=node;
                    if(star && cycle<15 && find(path+1,path+length,0)!=path+length) continue;
                    int begin=slot(inner,left),end=slot(prev,right);
                    Bits diff=cut[ids[inner][begin]]^cut[ids[prev][end]];
                    int delta=0;
                    for(int pos=1;pos<length-1;pos++){
                        int first=path[pos],second=path[pos+1];
                        auto &bits=cut[ids[first][slot(first,second)]];
                        delta+=int((bits^diff).count())-int(bits.count());
                    }
                    if(delta>0 && (delta>=128 || rng()>=accept[delta])) continue;
                    for(int pos=1;pos<length-1;pos++){
                        int first=path[pos],second=path[pos+1];
                        cut[ids[first][slot(first,second)]]^=diff;
                    }
                    adj[left][slot(left,inner)]=prev;
                    adj[right][slot(right,prev)]=inner;
                    swap(adj[inner][begin],adj[prev][end]);
                    swap(ids[inner][begin],ids[prev][end]);
                    cost+=delta;
                    if(cost<best.cost || (cost==best.cost && rng()%128==0)) best=*this;
                }
            }
            if(cycle%50==0 || cycle==cycles-1){
                cerr<<side<<" seed "<<seed<<" cycle "<<cycle<<" best "<<best.cost<<endl;
                best.save(string(getenv("STAR")?"scratch/star":"scratch/long")+to_string(side)+"_"+to_string(seed));
            }
        }
    }
};

int main(int argc,char **argv){
    if(argc!=5 || atoi(argv[3])<1 || atoi(argv[3])>8){
        cerr<<"usage: trees workers_for_L8 cycles total_workers last_seed\n";
        return 2;
    }
    vector<thread> pool;
    for(int worker=1;worker<=atoi(argv[3]);worker++) pool.emplace_back([=]{
        for(int seed=worker+10;seed<=atoi(argv[4]);seed+=atoi(argv[3])){
            if(worker<=atoi(argv[1])) Tree<8>(seed).run(seed,atoi(argv[2]));
            else Tree<16>(seed).run(seed,atoi(argv[2]));
        }
    });
    for(auto &worker:pool) worker.join();
}

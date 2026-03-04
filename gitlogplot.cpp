#include<iostream>
#include<algorithm>
#include<cstdlib>
#include<vector>
#include<cstdio>
#include<string>
#include<git2.h>
#include<SDL.h>
#include<cmath>
#include<map>
using namespace std;
const int MAX_SIDE=2000;
class Object
{
	public:
		int id,flag;
		git_oid oid;
};
class Blob:public Object
{
	public:
		string name;
		Object*parent;
};
class Tree:public Object
{
	public:
		string name;
		Object*parent;
		vector<Object*>son;
};
class Commit:public Object
{
	public:
		Commit()
		{
			loc=-1;
		}
		int author,loc;
		git_time_t time;
		Tree*root;
		vector<int>son;
		vector<int>parent;
		bool operator<(const Commit&another)const
		{
			return time<another.time;
		}
};
struct Author
{
	int id;
	string name,email;
	Uint32 color;
};
int width,height,commit_right,dfn;
double view_x,view_y,view_height;
Uint32 white;
vector<Uint32>branch;
vector<Uint32>running_branch;
vector<Commit>commit;
vector<Tree>tree;
vector<Blob>blob;
vector<Author>author;
map<git_commit*,int>map_commit;
map<git_tree*,int>map_tree;
map<string,int>map_blob;
map<string,int>map_author;
Uint32 cover[(MAX_SIDE+5)*(MAX_SIDE+5)];
int toint(char*goal)
{
	long long ans;
	ans=0;
	for(int i=0;i<=100;i++)
	{
		if(goal[i]=='\0')
		{
			break;
		}
		ans*=10;
		ans+=goal[i]-'0';
	}
	return ans;
}
Object*dfs_tree(git_repository*repo,git_tree*tree_point,Object*father,int depth)
{
	if(map_tree.find(tree_point)!=map_tree.end())
	{
		return&tree[map_tree[tree_point]];
	}
	Tree temp_tree;
	Blob temp_blob;
	git_tree*son_point;
	git_object_t son_type;
	temp_tree.id=tree.size();
	temp_tree.flag=2;
	map_tree[tree_point]=temp_tree.id;
	git_oid_cpy(&temp_tree.oid,git_tree_id(tree_point));
	temp_tree.parent=father;
	tree.push_back(temp_tree);
	tree[temp_tree.id].son.resize(git_tree_entrycount(tree_point));
	for(int i=0;i<tree[temp_tree.id].son.size();i++)
	{
		const git_tree_entry*temp_point=git_tree_entry_byindex(tree_point,i);
		son_type=git_tree_entry_type(temp_point);
		if(son_type==GIT_OBJECT_TREE)
		{
			const git_oid*son_oid=git_tree_entry_id(temp_point);
			git_tree_lookup(&son_point,repo,son_oid);
			tree[temp_tree.id].son[i]=dfs_tree(repo,son_point,&tree[temp_tree.id],depth+1);
			git_tree_free(son_point);
		}
		if(son_type==GIT_OBJECT_BLOB)
		{
			const git_oid*son_oid=git_tree_entry_id(temp_point);
			string oid_str=git_oid_tostr_s(son_oid);
			if(map_blob.find(oid_str)==map_blob.end())
			{
				map_blob[oid_str]=blob.size();
				temp_blob.id=blob.size();
				temp_blob.flag=1;
				git_oid_cpy(&temp_blob.oid,son_oid);
				temp_blob.parent=&tree[temp_tree.id];
				temp_blob.name=git_tree_entry_name(temp_point);
				blob.push_back(temp_blob);
			}
			tree[temp_tree.id].son[i]=&blob[map_blob[oid_str]];
		}
	}
	return&tree[temp_tree.id];
}
inline bool upd(int x,int y,Uint32 color)
{
	if(x>=0&&x<width&&y>=0&&y<height)
	{
		cover[y*width+x]=color;
		return 1;
	}
	return 0;
}
inline bool draw_circle(int x,int y,int r1,int r2,Uint32 color)
{
	static int range1,range2;
	static bool flag;
	flag=0;
	for(int i=1;i<=r2;i++)
	{
		if(i<r1)
		{
			range1=sqrt(r1*r1-((double)i-0.5)*((double)i-0.5));
		}
		else
		{
			range1=0;
		}
		range2=sqrt(r2*r2-((double)i-0.5)*((double)i-0.5))+0.5;
		for(int j=range1;j<=range2;j++)
		{
			flag|=upd(x+i,y+j,color);
			flag|=upd(x-j,y+i,color);
			flag|=upd(x-i,y-j,color);
			flag|=upd(x+j,y-i,color);
		}
	}
	upd(x,y,color);
	return flag;
}
inline bool draw_line(int x1,int y1,int x2,int y2,int d,Uint32 color)
{
	static bool flag;
	static double range1,range2,b;
	if(x1>x2)
	{
		swap(x1,x2);
		swap(y1,y2);
	}
	if(x1!=x2)
	{
		b=(double)d*sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1))/(x2-x1);
	}
	flag=0;
	draw_circle(x1,y1,0,d,color);
	draw_circle(x2,y2,0,d,color);
	for(int i=max(x1-d,0);i<=min(x2+d,width);i++)
	{
		if(x1!=x2)
		{
			range1=(double)(y2-y1)*(i-x1)/(x2-x1)+y1-b;
		}
		else
		{
			range1=0;
		}
		if(y1!=y2)
		{
			range1=max(range1,min((double)(x1-x2)*(i-x1)/(y2-y1)+y1,(double)(x1-x2)*(i-x2)/(y2-y1)+y2));
		}
		if(x1!=x2)
		{
			range2=(double)(y2-y1)*(i-x1)/(x2-x1)+y1+b;
		}
		else
		{
			range2=height-1;
		}
		if(y1!=y2)
		{
			range2=min(range2,max((double)(x1-x2)*(i-x1)/(y2-y1)+y1,(double)(x1-x2)*(i-x2)/(y2-y1)+y2));
		}
		for(int j=range1;j<range2+0.5;j++)
		{
			if(i>=0&&i<width&&j>=0&&j<height)
			{
				if(cover[j*width+i]==white)
				{
					cover[j*width+i]=color;
				}
				flag=1;
			}
		}
	}
	return flag;
}
inline bool draw_commit(int x1,int y1,int x2,int y2,int opt,Uint32 color)
{
	bool flag;
	double ratio,mid;
	flag=0;
	ratio=800.0/view_height;
	mid=branch.size();
	mid/=2;
	x1=width/2+((double)x1-mid)*ratio+view_x;
	x2=width/2+((double)x2-mid)*ratio+view_x;
	y1=(view_y-y1)*ratio;
	y2=(view_y-y2)*ratio;
	if((opt&1)!=0)
	{
		flag|=draw_line(x1,y1,x2,y2,ratio*0.03,color);
	}
	if((opt&2)!=0)
	{
		flag|=draw_circle(x1,y1,0,ratio*0.1,color);
	}
	if((opt&4)!=0)
	{
		flag!=draw_circle(x1,y1,0,ratio*0.3,color);
	}
	return flag;
}
void draw_branch()
{
	int flag;
	for(int i=0;i<branch.size();i++)
	{
		running_branch[i]=branch[i];
	}
	flag=0;
	for(int i=commit_right;i>=0;i--)
	{
		if(i>=commit.size())
		{
			continue;
		}
		flag++;
		for(int j=0;j<commit[i].parent.size();j++)
		{
			if(draw_commit(commit[i].loc,i,commit[commit[i].parent[j]].loc,i+1,1,author[commit[i].author].color)==1)
			{
				flag=0;
			}
		}
		for(int j=0;j<commit[i].son.size();j++)
		{
			if(draw_commit(commit[i].loc,i,commit[commit[i].son[j]].loc,i-1,1,author[commit[commit[i].son[j]].author].color)==1)
			{
				flag=0;
			}
		}
		for(int j=0;j<commit[i].parent.size();j++)
		{
			if(i==commit[commit[i].parent[j]].son[0])
			{
				running_branch[commit[commit[i].parent[j]].loc]=-1;
			}
		}
		if(i!=commit.size()-1)
		{
			for(int j=0;j<running_branch.size();j++)
			{
				if(running_branch[j]!=-1)
				{
					if(draw_commit(j,i,j,i+1,1,running_branch[j])==1)
					{
						flag=0;
					}
				}
			}
			for(int j=0;j<commit[i+1].son.size();j++)
			{
				running_branch[commit[commit[i+1].son[j]].loc]=author[commit[commit[i+1].son[j]].author].color;
			}
		}
		if(draw_commit(commit[i].loc,i,commit[i].loc,i,2,author[commit[i].author].color)==1)
		{
			flag=0;
		}
		running_branch[commit[i].loc]=author[commit[i].author].color;
		if(flag>2)
		{
			break;
		}
	}
	return;
}
int main(int argc,char*argv[])
{
	string in;
	Object temp_object;
	Author temp_author;
	char buffer[256];
	git_repository*repo;
	git_revwalk*walker;
	git_oid oid;
	git_commit*commit_point,*parent_point;
	git_tree*tree_point;
	Commit temp_commit;
	git_libgit2_init();
	cout<<"请输入一个本地仓库地址\n";
	getline(cin,in);
	if(git_repository_open(&repo,in.c_str())<0)
	{
		cout<<"查找仓库失败\n";
		return 0;
	}
	git_revwalk_new(&walker,repo);
	git_revwalk_push_head(walker);
	while(git_revwalk_next(&oid,walker)==0)
	{
		git_commit_lookup(&commit_point,repo,&oid);
		temp_commit.id=commit.size();
		temp_commit.flag=3;
		git_oid_cpy(&temp_commit.oid,git_commit_id(commit_point));
		const git_signature*author_point=git_commit_author(commit_point);
		if(map_author.find(author_point->name)==map_author.end())
		{
			temp_author.color=SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32),rand()%206+50,rand()%206+50,rand()%206+50,255);
			temp_author.name=author_point->name;
			temp_author.email=author_point->email;
			temp_author.id=author.size();
			map_author[author_point->name]=temp_author.id;
			author.push_back(temp_author);
		}
		temp_commit.author=map_author[author_point->name];
		temp_commit.time=git_commit_time(commit_point);
		map_commit[commit_point]=commit.size();
		commit.push_back(temp_commit);
		git_commit_tree(&tree_point,commit_point);
		dfs_tree(repo,tree_point,&commit[commit.size()-1],0);
		commit[commit.size()-1].root=&tree[map_tree[tree_point]];
		git_commit_free(commit_point);
	}
	git_revwalk_push_head(walker);
	int temp_k;
	temp_k=0;
	while(git_revwalk_next(&oid,walker)==0)
	{
		git_commit_lookup(&commit_point,repo,&oid);
		commit[temp_k].parent.resize(git_commit_parentcount(commit_point));
		for(int i=0;i<commit[temp_k].parent.size();i++)
		{
			git_commit_parent(&parent_point,commit_point,i);
			int parent_id;
			parent_id=map_commit[parent_point];
			commit[parent_id].son.push_back(temp_k);
			commit[temp_k].parent[i]=parent_id;
		}
		temp_k++;
		git_commit_free(commit_point);
	}
	git_revwalk_free(walker);
	git_repository_free(repo);
	git_libgit2_shutdown();
	string output;
	int temp_flag;
	branch.push_back(commit.size()-1);
	commit[commit.size()-1].loc=0;
	for(int i=commit.size()-2;i>=0;i--)
	{
		for(int j=0;j<branch.size();j++)
		{
			if(branch[j]==-1)
			{
				continue;
			}
			temp_flag=0;
			for(int k=0;k<commit[i].parent.size();k++)
			{
				if(branch[j]==commit[i].parent[k])
				{
					temp_flag=1;
					break;
				}
			}
			if(temp_flag==1)
			{
				if(i==commit[branch[j]].son[0])
				{
					if(commit[i].loc==-1)
					{
						commit[i].loc=j;
						branch[j]=i;
					}
					else
					{
						branch[j]=-1;
					}
				}
			}
		}
		if(commit[i].loc==-1)
		{
			for(int j=0;j<branch.size();j++)
			{
				if(branch[j]==-1)
				{
					branch[j]=i;
					commit[i].loc=j;
					break;
				}
			}
		}
		if(commit[i].loc==-1)
		{
			branch.push_back(i);
			commit[i].loc=branch.size()-1;
		}
	}
	for(int i=1;i<branch.size();i++)
	{
		branch[i]=-1;
	}
	branch[0]=author[commit[commit.size()-1].author].color;
	running_branch.resize(branch.size());
	commit_right=commit.size()-1;
	SDL_Window*window;
	SDL_Renderer*renderer;
	SDL_Texture*texture;
	width=800;
	height=600;
	if(SDL_Init(SDL_INIT_VIDEO)!=0)
	{
		return 1;
	}
	window=SDL_CreateWindow("gitlogplot",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,width,height,SDL_WINDOW_RESIZABLE|SDL_WINDOW_SHOWN);
	if(!window)
	{
		SDL_Quit();
		return 1;
	}
	renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
	if (!renderer)
	{
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}
	texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,width,height);
	if(!texture)
	{
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}
	view_x=0;
	view_y=commit.size();
	view_height=20;
	int running,state,x,y,last_x,last_y,flag;
	SDL_Event event;
	state=1;
	running=1;
	white=SDL_MapRGBA(SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32),255,255,255,255);
	for(int i=0;i<height;i++)
	{
		for(int j=0;j<width;j++)
		{
			cover[i*width+j]=white;
		}
	}
	draw_branch();
	SDL_UpdateTexture(texture,NULL,cover,width*sizeof(Uint32));
	SDL_RenderCopy(renderer,texture,NULL,NULL);
	SDL_RenderPresent(renderer);
	while(running)
	{
		flag=0;
		SDL_PollEvent(&event);
		switch(state)
		{
			case 1:
				switch(event.type)
				{
					case SDL_MOUSEBUTTONDOWN:
						state=2;
						x=event.button.x;
						y=event.button.y;
						last_x=x;
						last_y=y;
						state=2;
						break;
					case SDL_MOUSEWHEEL:
						flag=1;
						view_height-=event.wheel.y*5;
						if(view_height<1)
						{
							view_height=1;
						}
						break;
					case SDL_WINDOWEVENT:
						if(event.window.event==SDL_WINDOWEVENT_RESIZED)
						{
							SDL_GetWindowSize(window,&width,&height);
							SDL_SetWindowSize(window,width,height);
							texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,width,height);
							flag=1;
						}
						break;
				}
				break;
			case 2:
				switch(event.type)
				{
					case SDL_MOUSEBUTTONUP:
						state=1;
						break;
					case SDL_MOUSEMOTION:
						flag=1;
						x=event.button.x;
						y=event.button.y;
						if(abs(y-last_y)<abs(x-last_x))
						{
							view_x+=x-last_x;
						}
						view_y+=(double)(y-last_y)/height*view_height;
						if(view_y<view_height/2)
						{
							view_y=view_height/2;
						}
						if(view_y>commit.size()+view_height/2)
						{
							view_y=commit.size()+view_height/2;
						}
						if(y>last_y)
						{
							while(commit_right<=view_y&&commit_right<commit.size()-1)
							{
								branch[commit[commit_right].loc]=-1;
								for(int i=0;i<commit[commit_right].parent.size();i++)
								{
									branch[commit[commit[commit_right].parent[i]].loc]=author[commit[commit[commit_right].parent[i]].author].color;
								}
								commit_right++;
							}
						}
						if(y<last_y)
						{
							while(commit_right-1>=view_y&&commit_right>=1)
							{
								commit_right--;
								for(int i=0;i<commit[commit_right].parent.size();i++)
								{
									if(commit_right==commit[commit[commit_right].parent[i]].son[0])
									{
										branch[commit[commit[commit_right].parent[i]].loc]=-1;
									}
								}
								if(commit_right!=commit.size()-1)
								{
									for(int i=0;i<commit[commit_right+1].son.size();i++)
									{
										branch[commit[commit[commit_right+1].son[i]].loc]=author[commit[commit[commit_right+1].son[i]].author].color;
									}
								}
								branch[commit[commit_right].loc]=author[commit[commit_right].author].color;
							}
						}
						last_x=x;
						last_y=y;
						break;
				}
				break;
		}
		if(flag==1)
		{
			for(int i=0;i<height;i++)
			{
				for(int j=0;j<width;j++)
				{
					cover[i*width+j]=white;
				}
			}
			draw_branch();
			SDL_UpdateTexture(texture,NULL,cover,width*sizeof(Uint32));
			SDL_RenderCopy(renderer,texture,NULL,NULL);
			SDL_RenderPresent(renderer);
			SDL_Delay(10);
		}
	}
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
